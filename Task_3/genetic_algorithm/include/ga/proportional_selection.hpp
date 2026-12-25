#pragma once

#include "ga/selection.hpp"

namespace ga {

// Пропорциональный отбор S2
class ProportionalSelection final : public ISelection {
public:
    // Формирование родительского пула с учётом оценок особей
    [[nodiscard]] std::vector<std::size_t> Select(
        const std::vector<Individual>& population,
        std::mt19937& generator) const override;
};

}  // namespace ga
