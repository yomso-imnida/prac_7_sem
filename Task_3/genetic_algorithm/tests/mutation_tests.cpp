#include "ga/bit_flip_mutation.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>

namespace {

life::Field MakeGenome() {
    life::Field genome;

    for (std::size_t i = 0; i < genome.size(); i += 3) {
        genome.set(i);
    }

    return genome;
}

class MutationTest : public ::testing::Test {
protected:
    const ga::BitFlipMutation mutation;
    std::mt19937 generator{42};
};

// Детерминированные тесты

TEST_F(MutationTest, ZeroProbabilityPreservesGenome) {
    const auto original = MakeGenome();
    auto genome = original;

    mutation.Mutate(genome, 0.0, generator);

    EXPECT_EQ(genome, original);
}

TEST_F(MutationTest, UnitProbabilityFlipsAllBits) {
    const auto original = MakeGenome();
    auto genome = original;

    mutation.Mutate(genome, 1.0, generator);

    EXPECT_EQ(genome, ~original);
    EXPECT_EQ((genome ^ original).count(), life::kFieldSize);
}

TEST_F(MutationTest, EmptyGenomeBecomesFull) {
    life::Field genome;

    mutation.Mutate(genome, 1.0, generator);

    EXPECT_TRUE(genome.all());
}

TEST_F(MutationTest, FullGenomeBecomesEmpty) {
    life::Field genome;
    genome.set();

    mutation.Mutate(genome, 1.0, generator);

    EXPECT_TRUE(genome.none());
}

TEST_F(MutationTest, DoubleFullMutationRestoresGenome) {
    const auto original = MakeGenome();
    auto genome = original;

    mutation.Mutate(genome, 1.0, generator);
    mutation.Mutate(genome, 1.0, generator);

    EXPECT_EQ(genome, original);
}

TEST_F(MutationTest, SameSeedProducesSameMutation) {
    auto first = MakeGenome();
    auto second = first;

    std::mt19937 first_generator(123);
    std::mt19937 second_generator(123);

    mutation.Mutate(first, 0.3, first_generator);
    mutation.Mutate(second, 0.3, second_generator);

    EXPECT_EQ(first, second);
    EXPECT_EQ(first_generator, second_generator);
}

TEST_F(MutationTest, IndependentCopiesArePreserved) {
    const auto original = MakeGenome();

    auto first = original;
    auto second = original;

    mutation.Mutate(first, 1.0, generator);

    EXPECT_EQ(first, ~original);
    EXPECT_EQ(second, original);
}

TEST_F(MutationTest, ZeroAndUnitProbabilityPreserveGeneratorState) {
    auto genome = MakeGenome();
    const auto original_generator = generator;

    mutation.Mutate(genome, 0.0, generator);

    EXPECT_EQ(generator, original_generator);

    mutation.Mutate(genome, 1.0, generator);

    EXPECT_EQ(generator, original_generator);
}

// Проверка некорректных параметров

TEST_F(MutationTest, NegativeProbabilityRejected) {
    auto genome = MakeGenome();

    EXPECT_THROW(
        mutation.Mutate(genome, -0.1, generator),
        std::invalid_argument);
}

TEST_F(MutationTest, ProbabilityGreaterThanOneRejected) {
    auto genome = MakeGenome();

    EXPECT_THROW(
        mutation.Mutate(genome, 1.1, generator),
        std::invalid_argument);
}

TEST_F(MutationTest, NaNProbabilityRejected) {
    auto genome = MakeGenome();

    EXPECT_THROW(
        mutation.Mutate(
            genome,
            std::numeric_limits<double>::quiet_NaN(),
            generator),
        std::invalid_argument);
}

TEST_F(MutationTest, InfiniteProbabilityRejected) {
    auto genome = MakeGenome();

    const double infinity =
        std::numeric_limits<double>::infinity();

    EXPECT_THROW(
        mutation.Mutate(genome, infinity, generator),
        std::invalid_argument);

    EXPECT_THROW(
        mutation.Mutate(genome, -infinity, generator),
        std::invalid_argument);
}

TEST_F(MutationTest, InvalidProbabilityPreservesGenomeAndGenerator) {
    const auto original = MakeGenome();
    const auto original_generator = generator;

    const std::array<double, 5> invalid_probabilities{
        -0.1,
        1.1,
        std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity(),
        -std::numeric_limits<double>::infinity()
    };

    for (double probability : invalid_probabilities) {
        SCOPED_TRACE(probability);

        auto genome = original;

        EXPECT_THROW(
            mutation.Mutate(genome, probability, generator),
            std::invalid_argument);

        EXPECT_EQ(genome, original);
        EXPECT_EQ(generator, original_generator);
    }
}

// Статистические тесты

TEST_F(MutationTest, AverageMutationCountMatchesExpected) {
    constexpr int trials = 2000;

    const auto original = MakeGenome();

    const std::array<double, 3> probabilities{
        0.0004,
        0.01,
        0.5
    };

    for (double probability : probabilities) {
        SCOPED_TRACE(probability);

        std::mt19937 local_generator(42);
        std::size_t total_mutations = 0;

        for (int i = 0; i < trials; ++i) {
            auto genome = original;

            mutation.Mutate(
                genome, probability, local_generator);

            total_mutations += (genome ^ original).count();
        }

        const double expected =
            trials * static_cast<double>(life::kFieldSize) *
            probability;

        const double standard_deviation =
            std::sqrt(expected * (1.0 - probability));

        const double tolerance =
            6.0 * standard_deviation + 1.0;

        EXPECT_NEAR(
            static_cast<double>(total_mutations),
            expected,
            tolerance);
    }
}

TEST_F(MutationTest, ZeroOneAndMultipleBitMutationsArePossible) {
    constexpr int trials = 2000;
    constexpr double probability = 0.0004;

    const auto original = MakeGenome();

    std::mt19937 local_generator(123);

    int zero_mutations = 0;
    int one_mutation = 0;
    int multiple_mutations = 0;

    for (int i = 0; i < trials; ++i) {
        auto genome = original;

        mutation.Mutate(
            genome, probability, local_generator);

        const auto count = (genome ^ original).count();

        if (count == 0) {
            ++zero_mutations;
        } else if (count == 1) {
            ++one_mutation;
        } else {
            ++multiple_mutations;
        }
    }

    EXPECT_GT(zero_mutations, 0);
    EXPECT_GT(one_mutation, 0);
    EXPECT_GT(multiple_mutations, 0);
}

TEST_F(MutationTest, BitMutationsAreApproximatelyIndependent) {
    constexpr int trials = 2000;
    constexpr double probability = 0.5;

    const auto original = MakeGenome();

    // Крайние, соседние и удалённые биты,
    // а также биты на границе строк
    const std::array<
        std::pair<std::size_t, std::size_t>, 4> bit_pairs{{
        {0, life::kFieldSize - 1},
        {100, 101},
        {life::kFieldWidth - 1, life::kFieldWidth},
        {123, 1700}
    }};

    std::array<int, 4> first_counts{};
    std::array<int, 4> second_counts{};
    std::array<int, 4> both_counts{};

    std::mt19937 local_generator(456);

    for (int i = 0; i < trials; ++i) {
        auto genome = original;

        mutation.Mutate(
            genome, probability, local_generator);

        const auto changes = genome ^ original;

        for (std::size_t j = 0; j < bit_pairs.size(); ++j) {
            const auto [first, second] = bit_pairs[j];

            if (changes[first]) {
                ++first_counts[j];
            }

            if (changes[second]) {
                ++second_counts[j];
            }

            if (changes[first] && changes[second]) {
                ++both_counts[j];
            }
        }
    }

    for (std::size_t j = 0; j < bit_pairs.size(); ++j) {
        SCOPED_TRACE(j);

        const double first_frequency =
            static_cast<double>(first_counts[j]) / trials;

        const double second_frequency =
            static_cast<double>(second_counts[j]) / trials;

        const double both_frequency =
            static_cast<double>(both_counts[j]) / trials;

        EXPECT_NEAR(first_frequency, 0.5, 0.07);
        EXPECT_NEAR(second_frequency, 0.5, 0.07);
        EXPECT_NEAR(both_frequency, 0.25, 0.06);
    }
}

TEST_F(MutationTest, MutationDoesNotDependOnOriginalBitValues) {
    life::Field empty;
    life::Field full;
    full.set();

    const auto original_empty = empty;
    const auto original_full = full;

    std::mt19937 first_generator(42);
    std::mt19937 second_generator(42);

    mutation.Mutate(empty, 0.3, first_generator);
    mutation.Mutate(full, 0.3, second_generator);

    EXPECT_EQ(
        empty ^ original_empty,
        full ^ original_full);

    EXPECT_EQ(first_generator, second_generator);
}

}  // namespace
