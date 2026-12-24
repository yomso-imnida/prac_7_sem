#pragma once

#include "life/field.hpp"

#include <random>

namespace ga {

class IMutation {
public:
    virtual ~IMutation() = default;

    virtual void Mutate(life::Field& genome,
                        double probability,
                        std::mt19937& generator) const = 0;
};

}  // namespace ga
