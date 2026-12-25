#pragma once

#include <cstdint>

namespace ga {

// Параметры генетического алгоритма
struct GAConfig {
    int population_size = 100;             // Размер популяции
    double initial_alive_probability = 0.75; // Начальная заполненность
    double crossover_probability = 0.8;      // Вероятность скрещивания пары
    double mutation_probability = 0.0004;    // Вероятность мутации бита
    int max_stagnation_generations = 50;      // Предел смен без улучшения
    std::uint32_t seed = 42;                  // Начальное состояние генератора
};

}  // namespace ga
