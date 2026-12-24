#pragma once

#include <cstddef>

#include "ga/individual.hpp"

namespace ga {

struct GAResult {
    Individual best_individual;
    std::size_t generations = 0;
    std::size_t evaluations = 0;
};

}  // namespace ga
