#pragma once

#include "ga/crossover.hpp"

namespace ga {

class TwoPointCrossover final : public ICrossover {
public:
    [[nodiscard]] std::pair<life::Field, life::Field> Cross(
        const life::Field& first_parent,
        const life::Field& second_parent,
        std::mt19937& generator) const override;
};

}  // namespace ga
