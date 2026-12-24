#pragma once

#include <cstddef>

#include "ga/fitness.hpp"
#include "life/life_engine.hpp"

namespace ga {

class LifeFitness final : public IFitness {
public:
    explicit LifeFitness(int steps = kDefaultSteps);

    [[nodiscard]] FitnessResult Evaluate(const life::Field& field) const override;

private:
    static constexpr int kDefaultSteps = 100;

    std::size_t steps_;
    life::LifeEngine engine_;
};

}  // namespace ga
