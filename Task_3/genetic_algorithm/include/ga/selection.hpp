#pragma once

#include <cstddef>
#include <random>
#include <vector>

#include "ga/individual.hpp"

namespace ga {

// Абстрактный интерфейс селекции
class ISelection {
public:
    virtual ~ISelection() = default;

    // Формирование родительского пула в виде индексов особей
    [[nodiscard]] virtual std::vector<std::size_t> Select(
        const std::vector<Individual>& population,
        std::mt19937& generator) const = 0;
};

}  // namespace ga
