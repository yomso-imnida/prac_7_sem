#pragma once

#include "ga/mutation.hpp"

namespace ga {

// Побитовая мутация M1
class BitFlipMutation final : public IMutation {
public:
    // Независимое инвертирование каждого бита с заданной вероятностью
    void Mutate(life::Field& genome,
                double probability,
                std::mt19937& generator) const override;
};

}  // namespace ga
