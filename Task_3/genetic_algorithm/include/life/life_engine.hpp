#pragma once

#include <cstddef>

#include "life/field.hpp"

namespace life {

// Движок клеточного автомата Жизнь
class LifeEngine {
public:
    // Выполнение одного шага клеточного автомата
    [[nodiscard]] Field Step(const Field& field) const;

    // Моделирование заданного количества шагов
    [[nodiscard]] Field Simulate(const Field& field, std::size_t steps) const;
};

}  // namespace life
