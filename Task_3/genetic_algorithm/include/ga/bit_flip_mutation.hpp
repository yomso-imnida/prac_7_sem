#pragma once

#include "ga/mutation.hpp"

namespace ga {

class BitFlipMutation final : public IMutation {
public:
    void Mutate(life::Field& genome,
                double probability,
                std::mt19937& generator) const override;
};

}  // namespace ga
