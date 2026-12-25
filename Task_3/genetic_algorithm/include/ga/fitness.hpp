#pragma once

#include <cstddef>

#include "life/field.hpp"

namespace ga {

// Результат вычисления функции выживаемости
struct FitnessResult {
    std::size_t criterion = 0;          // Исходное значение критерия
    bool valid = false;                 // Допустимость решения
    std::size_t penalized_fitness = 0;   // Значение критерия с учётом штрафа
};

// Абстрактный интерфейс оценки особей
class IFitness {
public:
    virtual ~IFitness() = default;

    // Вычисление оценки начальной конфигурации поля
    [[nodiscard]] virtual FitnessResult Evaluate(const life::Field& field) const = 0;
};

}  // namespace ga
