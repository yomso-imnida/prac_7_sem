#pragma once

#include <cstdint>

namespace ga {

struct GAConfig {
    int population_size = 100;
    double initial_alive_probability = 0.75;
    double crossover_probability = 0.8;
    double mutation_probability = 0.0004;
    int max_stagnation_generations = 50;
    std::uint32_t seed = 42;
};

}  // namespace ga
