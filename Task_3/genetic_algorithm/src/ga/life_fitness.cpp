#include "ga/life_fitness.hpp"

#include <stdexcept>

namespace ga {
namespace {

constexpr std::size_t kPenalty = life::kFieldSize + 1;

}  // namespace

LifeFitness::LifeFitness(int steps) : steps_(0) {
    if (steps <= 0) {
        throw std::invalid_argument("Simulation step count must be positive");
    }

    steps_ = static_cast<std::size_t>(steps);
}

FitnessResult LifeFitness::Evaluate(const life::Field& field) const {
    // Вычисляем состояние после заданного числа шагов
    const auto current = engine_.Simulate(field, steps_);
    const auto criterion = current.count();

    // Проверяем нестационарность по следующему состоянию
    const auto next = engine_.Step(current);
    const bool valid = current != next;

    // Добавляем штраф только для недопустимых решений
    const auto penalized = valid ? criterion : criterion + kPenalty;

    return {criterion, valid, penalized};
}

}  // namespace ga
