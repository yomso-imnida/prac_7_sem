#include "ga/bit_flip_mutation.hpp"

#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace ga {

void BitFlipMutation::Mutate(life::Field& genome,
                             double probability,
                             std::mt19937& generator) const {
    // Проверка корректности вероятности мутации
    if (!std::isfinite(probability) ||
        probability < 0.0 || probability > 1.0) {
        throw std::invalid_argument(
            "Mutation probability must be finite and in [0, 1]");
    }

    // При нулевой вероятности хромосома не изменяется
    if (probability == 0.0) {
        return;
    }

    // При единичной вероятности инвертируются все биты
    if (probability == 1.0) {
        genome.flip();
        return;
    }

    // Независимое испытание Бернулли для каждого бита
    std::bernoulli_distribution mutate_bit(probability);

    for (std::size_t i = 0; i < genome.size(); ++i) {
        if (mutate_bit(generator)) {
            genome.flip(i);
        }
    }
}

}  // namespace ga
