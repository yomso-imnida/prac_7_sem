#include "ga/proportional_selection.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <vector>

namespace ga {
namespace {

// Создание популяции с заданными оценками
std::vector<Individual> MakePopulation(
    std::initializer_list<std::size_t> scores) {
    std::vector<Individual> population;

    for (const auto score : scores) {
        population.push_back({life::Field{}, {score, true, score}});
    }

    return population;
}

// Подсчёт количества копий каждой особи
std::vector<std::size_t> CountCopies(
    const std::vector<std::size_t>& pool,
    std::size_t populationSize) {
    std::vector<std::size_t> counts(populationSize, 0);

    for (const auto index : pool) {
        EXPECT_LT(index, populationSize);

        if (index < populationSize) {
            ++counts[index];
        }
    }

    return counts;
}

class ProportionalSelectionTest : public ::testing::Test {
protected:
    ProportionalSelection selection;
    std::mt19937 generator{42};
};

// Пустая популяция отклоняется
TEST_F(ProportionalSelectionTest, EmptyPopulationRejected) {
    const std::vector<Individual> population;

    EXPECT_THROW(
        (void)selection.Select(population, generator),
        std::invalid_argument);
}

// Единственная особь выбирается ровно один раз
TEST_F(ProportionalSelectionTest, SingleIndividualSelected) {
    const auto population = MakePopulation({3});
    const auto pool = selection.Select(population, generator);

    EXPECT_EQ(pool, (std::vector<std::size_t>{0}));
}

// Размер родительского пула совпадает с размером популяции
TEST_F(ProportionalSelectionTest, PoolSizeMatchesPopulationSize) {
    std::vector<Individual> population(100);

    for (std::size_t i = 0; i < population.size(); ++i) {
        population[i].evaluation = {i + 1, true, i + 1};
    }

    const auto pool = selection.Select(population, generator);

    EXPECT_EQ(pool.size(), population.size());
}

// Все индексы находятся в допустимом диапазоне
TEST_F(ProportionalSelectionTest, AllIndicesAreValid) {
    const auto population = MakePopulation({3, 5, 7, 11, 15, 20});
    const auto pool = selection.Select(population, generator);

    for (const auto index : pool) {
        EXPECT_LT(index, population.size());
    }
}

// Селекция не изменяет исходную популяцию
TEST_F(ProportionalSelectionTest, PopulationIsUnchanged) {
    auto population = MakePopulation({3, 7, 15, 15});

    for (std::size_t i = 0; i < population.size(); ++i) {
        population[i].genome.set(i);
    }

    const auto original = population;

    const auto pool = selection.Select(population, generator);

    EXPECT_EQ(pool.size(), population.size());
    ASSERT_EQ(population.size(), original.size());

    for (std::size_t i = 0; i < population.size(); ++i) {
        EXPECT_EQ(population[i].genome, original[i].genome);
        EXPECT_EQ(population[i].evaluation.criterion,
                  original[i].evaluation.criterion);
        EXPECT_EQ(population[i].evaluation.valid,
                  original[i].evaluation.valid);
        EXPECT_EQ(population[i].evaluation.penalized_fitness,
                  original[i].evaluation.penalized_fitness);
    }
}

// При одинаковых оценках каждая особь выбирается один раз
TEST_F(ProportionalSelectionTest, EqualFitnessSelectsEachIndividualOnce) {
    const auto population = MakePopulation({3, 3, 3, 3, 3, 3});

    for (int run = 0; run < 100; ++run) {
        const auto pool = selection.Select(population, generator);
        const auto counts = CountCopies(pool, population.size());

        EXPECT_EQ(counts, std::vector<std::size_t>(population.size(), 1));
    }
}

// Селекция поддерживает нечётный размер популяции
TEST_F(ProportionalSelectionTest, OddPopulationSizeSupported) {
    const auto population = MakePopulation({3, 7, 15, 31, 63});
    const auto pool = selection.Select(population, generator);

    EXPECT_EQ(pool.size(), 5u);

    for (const auto index : pool) {
        EXPECT_LT(index, population.size());
    }
}

// Отбор работает при отсутствии допустимых решений
TEST_F(ProportionalSelectionTest, AllInvalidIndividualsSupported) {
    const std::vector<Individual> population = {
        {life::Field{}, {0, false, 2501}},
        {life::Field{}, {4, false, 2505}},
        {life::Field{}, {8, false, 2509}},
        {life::Field{}, {12, false, 2513}}
    };

    const auto pool = selection.Select(population, generator);

    EXPECT_EQ(pool.size(), population.size());

    for (const auto index : pool) {
        EXPECT_LT(index, population.size());
    }
}

// Проверка гарантированных и дополнительных копий
TEST_F(ProportionalSelectionTest, GuaranteedAndFractionalCopies) {
    const auto population = MakePopulation({3, 7, 15, 15});

    for (int run = 0; run < 1000; ++run) {
        const auto pool = selection.Select(population, generator);
        const auto counts = CountCopies(pool, population.size());

        ASSERT_EQ(pool.size(), population.size());

        EXPECT_EQ(counts[0], 2u);
        EXPECT_EQ(counts[1], 1u);
        EXPECT_EQ(counts[2] + counts[3], 1u);
    }
}

// Количество копий находится между floor и ceil ожидаемого значения
TEST_F(ProportionalSelectionTest, CopyCountsStayWithinFloorAndCeiling) {
    const auto population = MakePopulation({3, 3, 7, 15});

    const std::array<double, 4> expected = {
        16.0 / 11.0,
        16.0 / 11.0,
        8.0 / 11.0,
        4.0 / 11.0
    };

    for (int run = 0; run < 1000; ++run) {
        const auto pool = selection.Select(population, generator);
        const auto counts = CountCopies(pool, population.size());

        ASSERT_EQ(pool.size(), population.size());

        for (std::size_t i = 0; i < counts.size(); ++i) {
            EXPECT_GE(counts[i],
                      static_cast<std::size_t>(std::floor(expected[i])));

            EXPECT_LE(counts[i],
                      static_cast<std::size_t>(std::ceil(expected[i])));
        }
    }
}

// Статистическая проверка математических ожиданий
TEST_F(ProportionalSelectionTest, AverageCopyCountsMatchExpected) {
    const auto population = MakePopulation({3, 3, 7, 15});

    constexpr int runs = 10000;
    std::array<std::size_t, 4> totals{};

    for (int run = 0; run < runs; ++run) {
        const auto pool = selection.Select(population, generator);
        const auto counts = CountCopies(pool, population.size());

        for (std::size_t i = 0; i < counts.size(); ++i) {
            totals[i] += counts[i];
        }
    }

    const std::array<double, 4> expected = {
        16.0 / 11.0,
        16.0 / 11.0,
        8.0 / 11.0,
        4.0 / 11.0
    };

    for (std::size_t i = 0; i < totals.size(); ++i) {
        const double average = static_cast<double>(totals[i]) / runs;

        EXPECT_NEAR(average, expected[i], 0.03);
    }
}

// Штраф уменьшает ожидаемое количество копий
TEST_F(ProportionalSelectionTest, PenaltyReducesExpectedCopyCount) {
    const std::vector<Individual> population = {
        {life::Field{}, {3, true, 3}},
        {life::Field{}, {0, false, 2501}}
    };

    constexpr int runs = 20000;
    std::size_t validCopies = 0;
    std::size_t invalidCopies = 0;

    for (int run = 0; run < runs; ++run) {
        const auto pool = selection.Select(population, generator);
        const auto counts = CountCopies(pool, population.size());

        validCopies += counts[0];
        invalidCopies += counts[1];
    }

    EXPECT_GT(validCopies, invalidCopies);
    EXPECT_GT(invalidCopies, 0u);

    const double averageInvalid =
        static_cast<double>(invalidCopies) / runs;

    EXPECT_NEAR(averageInvalid, 8.0 / 2506.0, 0.002);
}

// Родительский пул перемешивается
TEST_F(ProportionalSelectionTest, PoolIsShuffled) {
    const auto population = MakePopulation({3, 3, 3, 3, 3, 3});

    const auto first = selection.Select(population, generator);

    bool differentOrderFound = false;

    for (int run = 0; run < 100; ++run) {
        const auto pool = selection.Select(population, generator);

        if (pool != first) {
            differentOrderFound = true;
            break;
        }
    }

    EXPECT_TRUE(differentOrderFound);
}

// Одинаковые seed обеспечивают воспроизводимость отбора
TEST_F(ProportionalSelectionTest, SameSeedProducesSamePool) {
    const auto population = MakePopulation({3, 3, 7, 15});

    std::mt19937 firstGenerator(123);
    std::mt19937 secondGenerator(123);

    for (int run = 0; run < 100; ++run) {
        EXPECT_EQ(selection.Select(population, firstGenerator),
                  selection.Select(population, secondGenerator));
    }
}

// При последовательных запусках размер пула сохраняется
TEST_F(ProportionalSelectionTest, RepeatedCallsPreservePoolSize) {
    const auto population = MakePopulation({0, 3, 7, 15, 31, 2501});

    for (int run = 0; run < 1000; ++run) {
        const auto pool = selection.Select(population, generator);

        EXPECT_EQ(pool.size(), population.size());

        for (const auto index : pool) {
            EXPECT_LT(index, population.size());
        }
    }
}

// Проверка крайних значений оценки и отсутствия целочисленного переполнения
TEST_F(ProportionalSelectionTest, ZeroAndMaximumFitnessSupported) {
    const auto maximum = std::numeric_limits<std::size_t>::max();

    const auto population = MakePopulation({0, maximum});

    for (int run = 0; run < 100; ++run) {
        const auto pool = selection.Select(population, generator);
        const auto counts = CountCopies(pool, population.size());

        EXPECT_EQ(pool.size(), population.size());
        EXPECT_GE(counts[0], 1u);
        EXPECT_LE(counts[1], 1u);
    }
}

// Одинаковые хромосомы рассматриваются как отдельные особи
TEST_F(ProportionalSelectionTest, IdenticalGenomesAreSeparateIndividuals) {
    const auto population = MakePopulation({3, 3, 3, 3});

    auto pool = selection.Select(population, generator);

    std::sort(pool.begin(), pool.end());

    EXPECT_EQ(pool, (std::vector<std::size_t>{0, 1, 2, 3}));
}

}  // namespace
}  // namespace ga
