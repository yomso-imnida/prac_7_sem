#pragma once

#include "ga/fitness.hpp"
#include "life/field.hpp"

namespace ga {

struct Individual {
    life::Field genome;
    FitnessResult evaluation;
};

}  // namespace ga
