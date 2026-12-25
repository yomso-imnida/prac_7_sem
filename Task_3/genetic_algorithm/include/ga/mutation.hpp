#pragma once

#include "life/field.hpp"

#include <random>

namespace ga {

// Абстрактный интерфейс мутации
class IMutation {
public:
    virtual ~IMutation() = default;

    // Изменение переданной хромосомы с заданной вероятностью
    virtual void Mutate(life::Field& genome,
                        double probability,
                        std::mt19937& generator) const = 0;
};

}  // namespace ga
