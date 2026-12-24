#pragma once

#include <random>
#include <utility>

#include "life/field.hpp"

namespace ga {

class ICrossover {
public:
    virtual ~ICrossover() = default;

    [[nodiscard]] virtual std::pair<life::Field, life::Field> Cross(
        const life::Field& first_parent,
        const life::Field& second_parent,
        std::mt19937& generator) const = 0;
};

}  // namespace ga
