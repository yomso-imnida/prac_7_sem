#include "ga/proportional_selection.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <stdexcept>

namespace ga {
namespace {

// Вычисляем веса особей с учётом штрафа
std::vector<long double> CalculateWeights(
    const std::vector<Individual>& population) {
    std::vector<long double> weights;
    weights.reserve(population.size());

    for (const auto& individual : population) {
        const auto q = static_cast<long double>(
            individual.evaluation.penalized_fitness);

        weights.push_back(1.0L / (1.0L + q));
    }

    return weights;
}

// Добавляем гарантированные копии и сохраняем дробные части
std::vector<long double> AddGuaranteedCopies(
    const std::vector<long double>& weights,
    std::vector<std::size_t>& pool) {
    const auto sum = std::accumulate(weights.begin(), weights.end(), 0.0L);
    const auto mean = sum / static_cast<long double>(weights.size());

    std::vector<long double> fractions;
    fractions.reserve(weights.size());

    for (std::size_t i = 0; i < weights.size(); ++i) {
        const auto expected = weights[i] / mean;
        const auto integral = std::floor(expected);
        const auto copies = static_cast<std::size_t>(integral);

        if (copies > weights.size() - pool.size()) {
            throw std::logic_error("Too many guaranteed parent copies");
        }

        pool.insert(pool.end(), copies, i);
        fractions.push_back(expected - integral);
    }

    return fractions;
}

// Распределяем оставшиеся места систематическим случайным округлением
void AddFractionalCopies(const std::vector<long double>& fractions,
                         std::vector<std::size_t>& pool,
                         std::mt19937& generator) {
    const auto remaining = fractions.size() - pool.size();

    if (remaining == 0) {
        return;
    }

    auto eligible = static_cast<std::size_t>(
        std::count_if(fractions.begin(), fractions.end(),
                      [](long double fraction) {
                          return fraction > 0.0L;
                      }));

    const auto total = std::accumulate(
        fractions.begin(), fractions.end(), 0.0L);

    const auto target = static_cast<long double>(remaining);
    const auto n = static_cast<long double>(fractions.size());

    // Допуск зависит от машинной точности и размера популяции
    const auto tolerance =
        64.0L * std::numeric_limits<long double>::epsilon() * n * n;

    if (remaining > eligible || std::abs(total - target) > tolerance) {
        throw std::logic_error("Invalid fractional parent counts");
    }

    std::uniform_real_distribution<long double> distribution(0.0L, 1.0L);
    const auto offset = distribution(generator);

    std::size_t added = 0;
    long double cumulative = 0.0L;
    long double boundary = 0.0L;

    for (std::size_t i = 0; i < fractions.size(); ++i) {
        if (fractions[i] == 0.0L) {
            continue;
        }

        --eligible;
        cumulative += fractions[i];

        // Ограничиваем длину интервала единицей
        // и сохраняем возможность заполнить пул
        const auto lower = std::max(
            boundary, target - static_cast<long double>(eligible));

        const auto upper = std::min(target, boundary + 1.0L);
        const auto end = std::clamp(cumulative, lower, upper);

        if (std::abs(end - cumulative) > tolerance) {
            throw std::logic_error("Excessive fractional interval correction");
        }

        boundary = end;

        if (added == remaining) {
            continue;
        }

        const auto point = offset + static_cast<long double>(added);
        const bool mustSelect = remaining - added > eligible;

        // Каждая особь получает не более одной дополнительной копии
        if (point < boundary || mustSelect) {
            if (point - boundary > tolerance) {
                throw std::logic_error("Invalid systematic rounding point");
            }

            pool.push_back(i);
            ++added;
        }

        if (added < remaining &&
            offset + static_cast<long double>(added) < boundary - tolerance) {
            throw std::logic_error("Missed systematic rounding point");
        }
    }

    if (pool.size() != fractions.size()) {
        throw std::logic_error("Incorrect parent pool size");
    }
}

}  // namespace

std::vector<std::size_t> ProportionalSelection::Select(
    const std::vector<Individual>& population,
    std::mt19937& generator) const {
    if (population.empty()) {
        throw std::invalid_argument("Population must not be empty");
    }

    std::vector<std::size_t> pool;
    pool.reserve(population.size());

    const auto firstFitness =
        population.front().evaluation.penalized_fitness;

    const bool equalFitness = std::all_of(
        population.begin(), population.end(),
        [firstFitness](const Individual& individual) {
            return individual.evaluation.penalized_fitness == firstFitness;
        });

    // При одинаковых оценках каждая особь выбирается ровно один раз
    if (equalFitness) {
        pool.resize(population.size());
        std::iota(pool.begin(), pool.end(), std::size_t{0});
    } else {
        const auto weights = CalculateWeights(population);
        const auto fractions = AddGuaranteedCopies(weights, pool);

        AddFractionalCopies(fractions, pool, generator);
    }

    // Перемешиваем индексы перед формированием пар родителей
    std::shuffle(pool.begin(), pool.end(), generator);

    return pool;
}

}  // namespace ga
