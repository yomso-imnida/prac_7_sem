#include "ga/two_point_crossover.hpp"

#include <cstddef>
#include <random>
#include <utility>

namespace ga {
namespace {

static_assert(life::kFieldSize >= 3);

// Выбираем две различные внутренние точки разреза
std::pair<std::size_t, std::size_t> ChooseCutPoints(std::mt19937& generator) {
    std::uniform_int_distribution<std::size_t> firstDistribution(
        1, life::kFieldSize - 1);

    std::uniform_int_distribution<std::size_t> secondDistribution(
        1, life::kFieldSize - 2);

    auto first = firstDistribution(generator);
    auto second = secondDistribution(generator);

    // Исключаем первую точку из возможных значений второй
    if (second >= first) {
        ++second;
    }

    // Упорядочиваем точки разреза
    if (first > second) {
        std::swap(first, second);
    }

    return {first, second};
}

}  // namespace

std::pair<life::Field, life::Field> TwoPointCrossover::Cross(
    const life::Field& first_parent,
    const life::Field& second_parent,
    std::mt19937& generator) const {
    const auto [left, right] = ChooseCutPoints(generator);

    auto first_child = first_parent;
    auto second_child = second_parent;

    // Обмениваем биты внутри полуоткрытого интервала
    for (std::size_t i = left; i < right; ++i) {
        first_child[i] = second_parent[i];
        second_child[i] = first_parent[i];
    }

    return {first_child, second_child};
}

}  // namespace ga
