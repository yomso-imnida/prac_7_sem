#pragma once

#include <cstddef>

#include "life/field.hpp"

namespace life {

class LifeEngine {
public:
    [[nodiscard]] Field Step(const Field& field) const;
    [[nodiscard]] Field Simulate(const Field& field, std::size_t steps) const;
};

}  // namespace life
