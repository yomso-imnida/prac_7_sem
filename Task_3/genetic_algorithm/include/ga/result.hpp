#pragma once

#include <cstddef>

#include "ga/individual.hpp"

namespace ga {

// Результат выполнения генетического алгоритма
struct GAResult {
    Individual best_individual;  // Лучшее допустимое решение
    std::size_t generations = 0; // Количество смен популяции
    std::size_t evaluations = 0; // Количество оценок особей
};

}  // namespace ga
