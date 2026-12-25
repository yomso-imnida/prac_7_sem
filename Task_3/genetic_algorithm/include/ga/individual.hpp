#pragma once

#include "ga/fitness.hpp"
#include "life/field.hpp"

namespace ga {

// Оценённая особь генетического алгоритма
struct Individual {
    life::Field genome;       // Начальная конфигурация поля
    FitnessResult evaluation; // Результат оценки особи
};

}  // namespace ga
