#pragma once

#include "ga/selection.hpp"

namespace ga {

class ProportionalSelection final : public ISelection {
public:
    [[nodiscard]] std::vector<std::size_t> Select(
        const std::vector<Individual>& population,
        std::mt19937& generator) const override;
};

}  // namespace ga
