#pragma once

#include <cstddef>

#include "ga/fitness.hpp"
#include "life/life_engine.hpp"

namespace ga {

// Оценка конфигураций клеточного автомата
class LifeFitness final : public IFitness {
public:
    // Задание количества шагов моделирования
    explicit LifeFitness(int steps = kDefaultSteps);

    // Вычисление критерия, допустимости и штрафа
    [[nodiscard]] FitnessResult Evaluate(const life::Field& field) const override;

private:
    // Количество шагов моделирования по умолчанию
    static constexpr int kDefaultSteps = 100;

    std::size_t steps_;
    life::LifeEngine engine_;
};

}  // namespace ga
