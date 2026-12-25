#pragma once

#include "ga/crossover.hpp"

namespace ga {

// Двухточечное скрещивание C2
class TwoPointCrossover final : public ICrossover {
public:
    // Обмен участками хромосом между двумя точками разреза
    [[nodiscard]] std::pair<life::Field, life::Field> Cross(
        const life::Field& first_parent,
        const life::Field& second_parent,
        std::mt19937& generator) const override;
};

}  // namespace ga
