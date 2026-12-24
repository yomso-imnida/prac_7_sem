#pragma once

#include <cstddef>

#include "life/field.hpp"

namespace ga {

struct FitnessResult {
    std::size_t criterion = 0;
    bool valid = false;
    std::size_t penalized_fitness = 0;
};

class IFitness {
public:
    virtual ~IFitness() = default;

    [[nodiscard]] virtual FitnessResult Evaluate(const life::Field& field) const = 0;
};

}  // namespace ga
