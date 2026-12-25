#include "ga/genetic_algorithm.hpp"

#include "ga/bit_flip_mutation.hpp"
#include "ga/life_fitness.hpp"
#include "ga/proportional_selection.hpp"
#include "ga/two_point_crossover.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cstddef>
#include <initializer_list>
#include <limits>
#include <memory>
#include <numeric>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

using ::testing::_;
using ::testing::InSequence;
using ::testing::Invoke;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;
using ::testing::Throw;

using Population = std::vector<ga::Individual>;
using ParentPool = std::vector<std::size_t>;
using Children = std::pair<life::Field, life::Field>;

// Mock-реализации стратегий

class MockSelection : public ga::ISelection {
public:
    MOCK_METHOD(ParentPool, Select,
                (const Population&, std::mt19937&),
                (const, override));
};

class MockCrossover : public ga::ICrossover {
public:
    MOCK_METHOD(Children, Cross,
                (const life::Field&,
                 const life::Field&,
                 std::mt19937&),
                (const, override));
};

class MockMutation : public ga::IMutation {
public:
    MOCK_METHOD(void, Mutate,
                (life::Field&, double, std::mt19937&),
                (const, override));
};

class MockFitness : public ga::IFitness {
public:
    MOCK_METHOD(ga::FitnessResult, Evaluate,
                (const life::Field&),
                (const, override));
};

// Вспомогательные функции

ga::FitnessResult Valid(std::size_t criterion) {
    return {criterion, true, criterion};
}

ga::FitnessResult Invalid(std::size_t criterion) {
    return {
        criterion,
        false,
        criterion + life::kFieldSize + 1
    };
}

life::Field MarkedGenome(std::size_t index) {
    life::Field genome;
    genome.set(index);

    return genome;
}

ParentPool SequentialParents(std::size_t size) {
    ParentPool parents(size);

    std::iota(parents.begin(), parents.end(), std::size_t{0});

    return parents;
}

std::unique_ptr<ga::GeneticAlgorithm> MakeMockAlgorithm(
    ga::GAConfig config,
    int missing_strategy = -1) {
    std::unique_ptr<ga::ISelection> selection =
        std::make_unique<MockSelection>();

    std::unique_ptr<ga::ICrossover> crossover =
        std::make_unique<MockCrossover>();

    std::unique_ptr<ga::IMutation> mutation =
        std::make_unique<MockMutation>();

    std::unique_ptr<ga::IFitness> fitness =
        std::make_unique<MockFitness>();

    if (missing_strategy == 0) {
        selection.reset();
    }

    if (missing_strategy == 1) {
        crossover.reset();
    }

    if (missing_strategy == 2) {
        mutation.reset();
    }

    if (missing_strategy == 3) {
        fitness.reset();
    }

    return std::make_unique<ga::GeneticAlgorithm>(
        config,
        std::move(selection),
        std::move(crossover),
        std::move(mutation),
        std::move(fitness));
}

void CheckInvalidProbabilities(double ga::GAConfig::* member) {
    const double infinity =
        std::numeric_limits<double>::infinity();

    const double nan =
        std::numeric_limits<double>::quiet_NaN();

    for (double probability :
         {-0.1, 1.1, infinity, -infinity, nan}) {
        SCOPED_TRACE(probability);

        ga::GAConfig config;
        config.*member = probability;

        EXPECT_THROW(
            (void)MakeMockAlgorithm(config),
            std::invalid_argument);
    }
}

// Общая тестовая оснастка

class GeneticAlgorithmTest : public ::testing::Test {
protected:
    ga::GAConfig config;

    std::unique_ptr<NiceMock<MockSelection>> selection_owner =
        std::make_unique<NiceMock<MockSelection>>();

    std::unique_ptr<NiceMock<MockCrossover>> crossover_owner =
        std::make_unique<NiceMock<MockCrossover>>();

    std::unique_ptr<NiceMock<MockMutation>> mutation_owner =
        std::make_unique<NiceMock<MockMutation>>();

    std::unique_ptr<NiceMock<MockFitness>> fitness_owner =
        std::make_unique<NiceMock<MockFitness>>();

    MockSelection& selection = *selection_owner;
    MockCrossover& crossover = *crossover_owner;
    MockMutation& mutation = *mutation_owner;
    MockFitness& fitness = *fitness_owner;

    void SetUp() override {
        config.population_size = 2;
        config.initial_alive_probability = 0.0;
        config.crossover_probability = 0.0;
        config.mutation_probability = 0.0;
        config.max_stagnation_generations = 1;

        ON_CALL(selection, Select(_, _))
            .WillByDefault(Invoke(
                [](const Population& population, std::mt19937&) {
                    return SequentialParents(population.size());
                }));

        ON_CALL(crossover, Cross(_, _, _))
            .WillByDefault(Invoke(
                [](const life::Field& first,
                   const life::Field& second,
                   std::mt19937&) {
                    return Children{first, second};
                }));

        ON_CALL(fitness, Evaluate(_))
            .WillByDefault(Return(Valid(10)));
    }

    std::unique_ptr<ga::GeneticAlgorithm> MakeAlgorithm() {
        return std::make_unique<ga::GeneticAlgorithm>(
            config,
            std::move(selection_owner),
            std::move(crossover_owner),
            std::move(mutation_owner),
            std::move(fitness_owner));
    }

    ga::GAResult Run() {
        return MakeAlgorithm()->Run();
    }

    ga::GAResult RunWithEvaluations(
        const std::vector<ga::FitnessResult>& scores,
        std::vector<life::Field>* observed_genomes = nullptr) {
        std::size_t next = 0;

        EXPECT_CALL(fitness, Evaluate(_))
            .Times(static_cast<int>(scores.size()))
            .WillRepeatedly(Invoke(
                [&](const life::Field& genome) {
                    if (observed_genomes) {
                        observed_genomes->push_back(genome);
                    }

                    return scores.at(next++);
                }));

        return Run();
    }

    ga::GAResult RunWithGenerationScores(
        std::initializer_list<std::size_t> criteria) {
        std::vector<ga::FitnessResult> scores;

        for (std::size_t criterion : criteria) {
            for (int i = 0; i < config.population_size; ++i) {
                scores.push_back(Valid(criterion));
            }
        }

        return RunWithEvaluations(scores);
    }
};

// Проверка конфигурации и владения

TEST(GAConfigTest, DefaultConfig) {
    const ga::GAConfig config;

    EXPECT_EQ(config.population_size, 100);
    EXPECT_DOUBLE_EQ(config.initial_alive_probability, 0.75);
    EXPECT_DOUBLE_EQ(config.crossover_probability, 0.8);
    EXPECT_DOUBLE_EQ(config.mutation_probability, 0.0004);
    EXPECT_EQ(config.max_stagnation_generations, 50);
    EXPECT_EQ(config.seed, 42u);

    static_assert(
        !std::is_copy_constructible_v<ga::GeneticAlgorithm>);

    static_assert(
        !std::is_copy_assignable_v<ga::GeneticAlgorithm>);

    static_assert(
        !std::is_move_constructible_v<ga::GeneticAlgorithm>);

    static_assert(
        !std::is_move_assignable_v<ga::GeneticAlgorithm>);
}

TEST(GAConfigTest, InvalidPopulationSizeRejected) {
    for (int size : {-10, 0, 1, 3, 99}) {
        SCOPED_TRACE(size);

        ga::GAConfig config;
        config.population_size = size;

        EXPECT_THROW(
            (void)MakeMockAlgorithm(config),
            std::invalid_argument);
    }
}

TEST(GAConfigTest, InvalidInitialProbabilityRejected) {
    CheckInvalidProbabilities(
        &ga::GAConfig::initial_alive_probability);
}

TEST(GAConfigTest, InvalidCrossoverProbabilityRejected) {
    CheckInvalidProbabilities(
        &ga::GAConfig::crossover_probability);
}

TEST(GAConfigTest, InvalidMutationProbabilityRejected) {
    CheckInvalidProbabilities(
        &ga::GAConfig::mutation_probability);
}

TEST(GAConfigTest, InvalidStagnationLimitRejected) {
    for (int limit : {-1, 0}) {
        SCOPED_TRACE(limit);

        ga::GAConfig config;
        config.max_stagnation_generations = limit;

        EXPECT_THROW(
            (void)MakeMockAlgorithm(config),
            std::invalid_argument);
    }
}

TEST(GAConfigTest, NullStrategyRejected) {
    ga::GAConfig config;
    config.crossover_probability = 0.0;
    config.mutation_probability = 0.0;

    for (int strategy = 0; strategy < 4; ++strategy) {
        SCOPED_TRACE(strategy);

        EXPECT_THROW(
            (void)MakeMockAlgorithm(config, strategy),
            std::invalid_argument);
    }
}

TEST_F(GeneticAlgorithmTest, ConfigIsStoredByValue) {
    EXPECT_CALL(selection, Select(_, _)).Times(1);

    EXPECT_CALL(mutation, Mutate(_, 0.0, _)).Times(2);

    auto algorithm = MakeAlgorithm();

    config.population_size = 10;
    config.mutation_probability = 1.0;
    config.max_stagnation_generations = 5;

    const auto result = algorithm->Run();

    EXPECT_EQ(result.generations, 1u);
    EXPECT_EQ(result.evaluations, 4u);
}

TEST_F(GeneticAlgorithmTest, ConstructorDoesNotRunAlgorithm) {
    EXPECT_CALL(selection, Select(_, _)).Times(0);
    EXPECT_CALL(crossover, Cross(_, _, _)).Times(0);
    EXPECT_CALL(mutation, Mutate(_, _, _)).Times(0);
    EXPECT_CALL(fitness, Evaluate(_)).Times(0);

    auto algorithm = MakeAlgorithm();

    EXPECT_NE(algorithm, nullptr);
}

// Проверка начальной популяции

TEST_F(GeneticAlgorithmTest, InitialPopulationHasConfiguredSize) {
    config.population_size = 6;

    EXPECT_CALL(selection, Select(_, _))
        .WillOnce(Invoke(
            [](const Population& population, std::mt19937&) {
                EXPECT_EQ(population.size(), 6u);

                return SequentialParents(population.size());
            }));

    (void)Run();
}

TEST_F(GeneticAlgorithmTest, ZeroInitialProbabilityProducesEmptyFields) {
    config.initial_alive_probability = 0.0;

    EXPECT_CALL(selection, Select(_, _))
        .WillOnce(Invoke(
            [](const Population& population, std::mt19937&) {
                for (const auto& individual : population) {
                    EXPECT_TRUE(individual.genome.none());
                }

                return SequentialParents(population.size());
            }));

    (void)Run();
}

TEST_F(GeneticAlgorithmTest, UnitInitialProbabilityProducesFullFields) {
    config.initial_alive_probability = 1.0;

    EXPECT_CALL(selection, Select(_, _))
        .WillOnce(Invoke(
            [](const Population& population, std::mt19937&) {
                for (const auto& individual : population) {
                    EXPECT_TRUE(individual.genome.all());
                }

                return SequentialParents(population.size());
            }));

    (void)Run();
}

TEST_F(GeneticAlgorithmTest, InitialPopulationIsEvaluated) {
    EXPECT_CALL(fitness, Evaluate(_))
        .Times(4)
        .WillOnce(Return(Valid(7)))
        .WillOnce(Return(Invalid(3)))
        .WillRepeatedly(Return(Valid(20)));

    EXPECT_CALL(selection, Select(_, _))
        .WillOnce(Invoke(
            [](const Population& population, std::mt19937&) {
                EXPECT_EQ(population.at(0).evaluation.criterion, 7u);
                EXPECT_TRUE(population.at(0).evaluation.valid);

                EXPECT_EQ(population.at(1).evaluation.criterion, 3u);
                EXPECT_FALSE(population.at(1).evaluation.valid);

                EXPECT_EQ(
                    population.at(1).evaluation.penalized_fitness,
                    2504u);

                return SequentialParents(population.size());
            }));

    (void)Run();
}

TEST_F(GeneticAlgorithmTest, InitialPopulationDensityMatchesProbability) {
    config.population_size = 20;
    config.initial_alive_probability = 0.75;

    EXPECT_CALL(selection, Select(_, _))
        .WillOnce(Invoke(
            [](const Population& population, std::mt19937&) {
                std::size_t alive = 0;

                for (const auto& individual : population) {
                    alive += individual.genome.count();
                }

                const double density =
                    static_cast<double>(alive) /
                    (population.size() * life::kFieldSize);

                EXPECT_NEAR(density, 0.75, 0.02);

                return SequentialParents(population.size());
            }));

    (void)Run();
}

// Проверка последовательности операций

void CheckOperationOrder(int population_size) {
    ga::GAConfig config;

    config.population_size = population_size;
    config.initial_alive_probability = 0.0;
    config.crossover_probability = 1.0;
    config.mutation_probability = 0.25;
    config.max_stagnation_generations = 1;

    auto selection =
        std::make_unique<StrictMock<MockSelection>>();

    auto crossover =
        std::make_unique<StrictMock<MockCrossover>>();

    auto mutation =
        std::make_unique<StrictMock<MockMutation>>();

    auto fitness =
        std::make_unique<StrictMock<MockFitness>>();

    const life::Field empty;

    InSequence sequence;

    // Оценка всей начальной популяции
    for (int i = 0; i < population_size; ++i) {
        EXPECT_CALL(*fitness, Evaluate(empty))
            .WillOnce(Return(Valid(10)));
    }

    EXPECT_CALL(*selection, Select(_, _))
        .WillOnce(Return(SequentialParents(population_size)));

    // Сначала выполняются все скрещивания
    for (int i = 0; i < population_size; i += 2) {
        EXPECT_CALL(*crossover, Cross(empty, empty, _))
            .WillOnce(Return(Children{
                MarkedGenome(i),
                MarkedGenome(i + 1)
            }));
    }

    // Затем мутируются все потомки
    for (int i = 0; i < population_size; ++i) {
        EXPECT_CALL(
            *mutation,
            Mutate(::testing::Eq(MarkedGenome(i)), 0.25, _))
            .WillOnce(Invoke(
                [](life::Field& genome, double, std::mt19937&) {
                    genome.set(100);
                }));
    }

    // Оценка начинается после завершения мутации
    for (int i = 0; i < population_size; ++i) {
        auto genome = MarkedGenome(i);
        genome.set(100);

        EXPECT_CALL(*fitness, Evaluate(genome))
            .WillOnce(Return(Valid(10)));
    }

    ga::GeneticAlgorithm algorithm(
        config,
        std::move(selection),
        std::move(crossover),
        std::move(mutation),
        std::move(fitness));

    const auto result = algorithm.Run();

    EXPECT_EQ(result.generations, 1u);

    EXPECT_EQ(
        result.evaluations,
        static_cast<std::size_t>(2 * population_size));
}

TEST(GeneticAlgorithmOrderTest, OperationsAreCalledInCorrectOrder) {
    CheckOperationOrder(2);
}

TEST(GeneticAlgorithmOrderTest, AllCrossoversPrecedeAllMutations) {
    CheckOperationOrder(4);
}

// Проверка формирования новых поколений

TEST_F(GeneticAlgorithmTest, PopulationSizeRemainsConstant) {
    config.population_size = 6;
    config.max_stagnation_generations = 3;

    EXPECT_CALL(selection, Select(_, _))
        .Times(3)
        .WillRepeatedly(Invoke(
            [](const Population& population, std::mt19937&) {
                EXPECT_EQ(population.size(), 6u);

                return SequentialParents(population.size());
            }));

    const auto result = Run();

    EXPECT_EQ(result.generations, 3u);
    EXPECT_EQ(result.evaluations, 24u);
}

TEST_F(GeneticAlgorithmTest, SelectedIndicesDetermineParents) {
    config.population_size = 4;
    config.initial_alive_probability = 0.75;
    config.crossover_probability = 1.0;

    const ParentPool indices{2, 0, 3, 1};

    std::vector<life::Field> expected_parents;

    EXPECT_CALL(selection, Select(_, _))
        .WillOnce(Invoke(
            [&](const Population& population, std::mt19937&) {
                for (std::size_t index : indices) {
                    expected_parents.push_back(
                        population.at(index).genome);
                }

                return indices;
            }));

    std::size_t next = 0;

    EXPECT_CALL(crossover, Cross(_, _, _))
        .Times(2)
        .WillRepeatedly(Invoke(
            [&](const life::Field& first,
                const life::Field& second,
                std::mt19937&) {
                EXPECT_EQ(first, expected_parents.at(next++));
                EXPECT_EQ(second, expected_parents.at(next++));

                return Children{first, second};
            }));

    (void)Run();
}

TEST_F(GeneticAlgorithmTest, RepeatedParentIndicesAreAllowed) {
    config.initial_alive_probability = 0.75;
    config.crossover_probability = 1.0;

    life::Field expected_parent;

    EXPECT_CALL(selection, Select(_, _))
        .WillOnce(Invoke(
            [&](const Population& population, std::mt19937&) {
                expected_parent = population.at(1).genome;

                return ParentPool{1, 1};
            }));

    EXPECT_CALL(crossover, Cross(_, _, _))
        .WillOnce(Invoke(
            [&](const life::Field& first,
                const life::Field& second,
                std::mt19937&) {
                EXPECT_EQ(first, expected_parent);
                EXPECT_EQ(second, expected_parent);

                return Children{first, second};
            }));

    (void)Run();
}

TEST_F(GeneticAlgorithmTest, ZeroCrossoverProbabilitySkipsCrossover) {
    config.crossover_probability = 0.0;

    EXPECT_CALL(crossover, Cross(_, _, _)).Times(0);

    (void)Run();
}

TEST_F(GeneticAlgorithmTest, UnitCrossoverProbabilityCrossesEveryPair) {
    config.population_size = 6;
    config.crossover_probability = 1.0;
    config.max_stagnation_generations = 3;

    EXPECT_CALL(crossover, Cross(_, _, _)).Times(9);

    (void)Run();
}

TEST_F(GeneticAlgorithmTest, ParentsAreCopiedWhenCrossoverIsSkipped) {
    config.initial_alive_probability = 0.75;
    config.crossover_probability = 0.0;

    std::vector<life::Field> expected_children;

    EXPECT_CALL(selection, Select(_, _))
        .WillOnce(Invoke(
            [&](const Population& population, std::mt19937&) {
                expected_children = {
                    population.at(1).genome,
                    population.at(0).genome
                };

                return ParentPool{1, 0};
            }));

    EXPECT_CALL(crossover, Cross(_, _, _)).Times(0);

    std::size_t next = 0;

    EXPECT_CALL(mutation, Mutate(_, _, _))
        .Times(2)
        .WillRepeatedly(Invoke(
            [&](life::Field& genome, double, std::mt19937&) {
                EXPECT_EQ(genome, expected_children.at(next++));
            }));

    (void)Run();
}

TEST_F(GeneticAlgorithmTest, EveryOffspringIsMutated) {
    config.population_size = 4;
    config.max_stagnation_generations = 3;
    config.mutation_probability = 0.0;

    EXPECT_CALL(mutation, Mutate(_, 0.0, _)).Times(12);

    (void)Run();
}

TEST_F(GeneticAlgorithmTest, MutationProbabilityIsPassedCorrectly) {
    config.mutation_probability = 0.013;

    EXPECT_CALL(mutation, Mutate(_, 0.013, _)).Times(2);

    (void)Run();
}

TEST_F(GeneticAlgorithmTest, FitnessEvaluatesMutatedGenomes) {
    const life::Field empty;

    const auto mutated = MarkedGenome(77);

    EXPECT_CALL(mutation, Mutate(_, _, _))
        .Times(2)
        .WillRepeatedly(Invoke(
            [](life::Field& genome, double, std::mt19937&) {
                genome.set(77);
            }));

    EXPECT_CALL(fitness, Evaluate(empty))
        .Times(2)
        .WillRepeatedly(Return(Valid(10)));

    EXPECT_CALL(fitness, Evaluate(mutated))
        .Times(2)
        .WillRepeatedly(Return(Valid(10)));

    (void)Run();
}

TEST_F(GeneticAlgorithmTest, UnchangedOffspringAreReevaluated) {
    config.initial_alive_probability = 0.0;
    config.crossover_probability = 0.0;
    config.mutation_probability = 0.0;

    const life::Field empty;

    EXPECT_CALL(fitness, Evaluate(empty))
        .Times(4)
        .WillRepeatedly(Return(Valid(10)));

    const auto result = Run();

    EXPECT_EQ(result.evaluations, 4u);
}

TEST_F(GeneticAlgorithmTest, InvalidOffspringRemainInPopulation) {
    config.max_stagnation_generations = 2;

    EXPECT_CALL(selection, Select(_, _))
        .WillOnce(Return(ParentPool{0, 1}))
        .WillOnce(Invoke(
            [](const Population& population, std::mt19937&) {
                EXPECT_EQ(population.size(), 2u);
                EXPECT_FALSE(population.at(0).evaluation.valid);
                EXPECT_TRUE(population.at(1).evaluation.valid);

                return ParentPool{0, 1};
            }));

    const auto result = RunWithEvaluations({
        Valid(10), Valid(11),
        Invalid(0), Valid(12),
        Valid(14), Valid(15)
    });

    EXPECT_EQ(result.generations, 2u);
    EXPECT_EQ(result.best_individual.evaluation.criterion, 10u);
}

// Проверка сохранения глобального лучшего решения

TEST_F(GeneticAlgorithmTest, BestInitialIndividualIsFound) {
    config.initial_alive_probability = 0.75;

    std::vector<life::Field> genomes;

    const auto result = RunWithEvaluations({
        Valid(20), Valid(10),
        Valid(30), Valid(40)
    }, &genomes);

    EXPECT_EQ(result.best_individual.evaluation.criterion, 10u);
    EXPECT_EQ(result.best_individual.genome, genomes.at(1));
}

TEST_F(GeneticAlgorithmTest, InvalidIndividualsCannotBecomeBest) {
    config.initial_alive_probability = 0.75;

    std::vector<life::Field> genomes;

    const auto result = RunWithEvaluations({
        Invalid(0), Valid(15),
        Invalid(0), Valid(20)
    }, &genomes);

    EXPECT_TRUE(result.best_individual.evaluation.valid);
    EXPECT_EQ(result.best_individual.evaluation.criterion, 15u);
    EXPECT_EQ(result.best_individual.genome, genomes.at(1));
}

TEST_F(GeneticAlgorithmTest, BetterIndividualReplacesGlobalBest) {
    ON_CALL(mutation, Mutate(_, _, _))
        .WillByDefault(Invoke(
            [](life::Field& genome, double, std::mt19937&) {
                genome.set(5);
            }));

    std::vector<life::Field> genomes;

    const auto result = RunWithEvaluations({
        Valid(20), Valid(21),
        Valid(8), Valid(9),
        Valid(9), Valid(10)
    }, &genomes);

    EXPECT_EQ(result.best_individual.evaluation.criterion, 8u);
    EXPECT_EQ(result.best_individual.genome, genomes.at(2));
    EXPECT_EQ(result.best_individual.genome, MarkedGenome(5));
}

TEST_F(GeneticAlgorithmTest, EqualCriterionDoesNotReplaceBest) {
    config.initial_alive_probability = 0.75;

    ON_CALL(mutation, Mutate(_, _, _))
        .WillByDefault(Invoke(
            [](life::Field& genome, double, std::mt19937&) {
                genome.flip();
            }));

    std::vector<life::Field> genomes;

    const auto result = RunWithEvaluations({
        Valid(10), Valid(10),
        Valid(10), Valid(10)
    }, &genomes);

    EXPECT_NE(genomes.at(0), genomes.at(1));
    EXPECT_NE(genomes.at(0), genomes.at(2));

    EXPECT_EQ(result.best_individual.genome, genomes.at(0));
    EXPECT_EQ(result.best_individual.evaluation.criterion, 10u);
}

TEST_F(GeneticAlgorithmTest, GlobalBestSurvivesPopulationReplacement) {
    ON_CALL(mutation, Mutate(_, _, _))
        .WillByDefault(Invoke(
            [](life::Field& genome, double, std::mt19937&) {
                genome.set(200);
            }));

    const auto result = RunWithEvaluations({
        Valid(10), Valid(11),
        Valid(20), Valid(21)
    });

    EXPECT_TRUE(result.best_individual.genome.none());
    EXPECT_EQ(result.best_individual.evaluation.criterion, 10u);
}

TEST_F(GeneticAlgorithmTest, GlobalBestIsNotForcedIntoNextPopulation) {
    config.max_stagnation_generations = 2;

    ON_CALL(mutation, Mutate(_, _, _))
        .WillByDefault(Invoke(
            [](life::Field& genome, double, std::mt19937&) {
                genome.set(42);
            }));

    EXPECT_CALL(selection, Select(_, _))
        .WillOnce(Return(ParentPool{0, 1}))
        .WillOnce(Invoke(
            [](const Population& population, std::mt19937&) {
                for (const auto& individual : population) {
                    EXPECT_EQ(individual.genome, MarkedGenome(42));
                }

                return ParentPool{0, 1};
            }));

    const auto result = Run();

    EXPECT_TRUE(result.best_individual.genome.none());
    EXPECT_EQ(result.generations, 2u);
}

// Проверка критерия останова

TEST_F(GeneticAlgorithmTest, StopsAfterConfiguredStagnation) {
    config.max_stagnation_generations = 3;

    const auto result = Run();

    EXPECT_EQ(result.generations, 3u);
    EXPECT_EQ(result.evaluations, 8u);
}

TEST_F(GeneticAlgorithmTest, InitialPopulationIsGenerationZero) {
    config.population_size = 4;
    config.max_stagnation_generations = 1;

    EXPECT_CALL(selection, Select(_, _)).Times(1);
    EXPECT_CALL(fitness, Evaluate(_)).Times(8);

    const auto result = Run();

    EXPECT_EQ(result.generations, 1u);
    EXPECT_EQ(result.evaluations, 8u);
}

TEST_F(GeneticAlgorithmTest, ImprovementResetsStagnationCounter) {
    config.max_stagnation_generations = 3;

    const auto result = RunWithGenerationScores({
        10, 10, 8, 8, 8, 8
    });

    EXPECT_EQ(result.generations, 5u);
    EXPECT_EQ(result.best_individual.evaluation.criterion, 8u);
}

TEST_F(GeneticAlgorithmTest, EqualCriterionDoesNotResetStagnation) {
    config.max_stagnation_generations = 2;

    const auto result = RunWithGenerationScores({
        10, 10, 10
    });

    EXPECT_EQ(result.generations, 2u);
}

TEST_F(GeneticAlgorithmTest, WorsePopulationDoesNotResetStagnation) {
    config.max_stagnation_generations = 2;

    const auto result = RunWithGenerationScores({
        10, 11, 12
    });

    EXPECT_EQ(result.generations, 2u);
    EXPECT_EQ(result.best_individual.evaluation.criterion, 10u);
}

TEST_F(
    GeneticAlgorithmTest,
    ImprovementOnLastAllowedGenerationContinuesRun) {
    config.max_stagnation_generations = 3;

    const auto result = RunWithGenerationScores({
        10, 10, 10, 9, 9, 9, 9
    });

    EXPECT_EQ(result.generations, 6u);
    EXPECT_EQ(result.best_individual.evaluation.criterion, 9u);
}

TEST_F(GeneticAlgorithmTest, FirstValidIndividualResetsStagnation) {
    config.max_stagnation_generations = 2;

    const auto result = RunWithEvaluations({
        Invalid(0), Invalid(0),
        Invalid(0), Invalid(0),
        Valid(12), Valid(14),
        Valid(12), Valid(14),
        Valid(12), Valid(14)
    });

    EXPECT_EQ(result.generations, 4u);
    EXPECT_TRUE(result.best_individual.evaluation.valid);
    EXPECT_EQ(result.best_individual.evaluation.criterion, 12u);
}

TEST_F(GeneticAlgorithmTest, NoValidSolutionThrowsRuntimeError) {
    config.max_stagnation_generations = 3;

    EXPECT_CALL(selection, Select(_, _)).Times(3);

    EXPECT_CALL(fitness, Evaluate(_))
        .Times(8)
        .WillRepeatedly(Return(Invalid(0)));

    EXPECT_THROW((void)Run(), std::runtime_error);
}

TEST_F(GeneticAlgorithmTest, DefaultLimitStopsAfter50Changes) {
    config.max_stagnation_generations =
        ga::GAConfig{}.max_stagnation_generations;

    EXPECT_CALL(selection, Select(_, _)).Times(50);

    const auto result = Run();

    EXPECT_EQ(result.generations, 50u);
    EXPECT_EQ(result.evaluations, 102u);
}

// Проверка статистики и ошибок стратегий

TEST_F(GeneticAlgorithmTest, EvaluationCountIsCorrect) {
    config.population_size = 4;
    config.max_stagnation_generations = 2;

    EXPECT_CALL(fitness, Evaluate(_)).Times(12);

    const auto result = Run();

    EXPECT_EQ(result.evaluations, 12u);

    EXPECT_EQ(
        result.evaluations,
        config.population_size * (result.generations + 1));
}

TEST_F(GeneticAlgorithmTest, GenerationCountIsCorrect) {
    config.max_stagnation_generations = 3;

    EXPECT_CALL(selection, Select(_, _)).Times(3);
    EXPECT_CALL(mutation, Mutate(_, _, _)).Times(6);

    const auto result = Run();

    EXPECT_EQ(result.generations, 3u);
}

TEST_F(GeneticAlgorithmTest, InvalidParentPoolSizeRejected) {
    EXPECT_CALL(selection, Select(_, _))
        .WillOnce(Return(ParentPool{0}));

    EXPECT_CALL(crossover, Cross(_, _, _)).Times(0);
    EXPECT_CALL(mutation, Mutate(_, _, _)).Times(0);

    EXPECT_THROW((void)Run(), std::logic_error);
}

TEST_F(GeneticAlgorithmTest, InvalidParentIndexRejected) {
    config.crossover_probability = 1.0;

    EXPECT_CALL(selection, Select(_, _))
        .WillOnce(Return(ParentPool{0, 2}));

    EXPECT_CALL(crossover, Cross(_, _, _)).Times(0);
    EXPECT_CALL(mutation, Mutate(_, _, _)).Times(0);

    EXPECT_THROW((void)Run(), std::logic_error);
}

TEST_F(GeneticAlgorithmTest, StrategyExceptionIsPropagated) {
    EXPECT_CALL(selection, Select(_, _))
        .WillOnce(Throw(std::domain_error("Selection failed")));

    EXPECT_THROW((void)Run(), std::domain_error);
}

// Интеграционное тестирование

std::unique_ptr<ga::GeneticAlgorithm> MakeRealAlgorithm(
    const ga::GAConfig& config) {
    return std::make_unique<ga::GeneticAlgorithm>(
        config,
        std::make_unique<ga::ProportionalSelection>(),
        std::make_unique<ga::TwoPointCrossover>(),
        std::make_unique<ga::BitFlipMutation>(),
        std::make_unique<ga::LifeFitness>());
}

void ExpectEqualResults(const ga::GAResult& first,
                        const ga::GAResult& second) {
    EXPECT_EQ(
        first.best_individual.genome,
        second.best_individual.genome);

    EXPECT_EQ(
        first.best_individual.evaluation.criterion,
        second.best_individual.evaluation.criterion);

    EXPECT_EQ(
        first.best_individual.evaluation.valid,
        second.best_individual.evaluation.valid);

    EXPECT_EQ(
        first.best_individual.evaluation.penalized_fitness,
        second.best_individual.evaluation.penalized_fitness);

    EXPECT_EQ(first.generations, second.generations);
    EXPECT_EQ(first.evaluations, second.evaluations);
}

TEST(GeneticAlgorithmIntegrationTest, RealStrategiesReturnValidResult) {
    ga::GAConfig config;

    config.population_size = 10;
    config.max_stagnation_generations = 3;
    config.seed = 42;

    const auto result = MakeRealAlgorithm(config)->Run();

    EXPECT_TRUE(result.best_individual.evaluation.valid);

    const ga::LifeFitness fitness;

    const auto actual_evaluation =
        fitness.Evaluate(result.best_individual.genome);

    EXPECT_TRUE(actual_evaluation.valid);

    EXPECT_EQ(
        result.best_individual.evaluation.criterion,
        actual_evaluation.criterion);

    EXPECT_EQ(
        result.best_individual.evaluation.penalized_fitness,
        actual_evaluation.penalized_fitness);

    EXPECT_GE(
        result.generations,
        static_cast<std::size_t>(
            config.max_stagnation_generations));

    EXPECT_EQ(
        result.evaluations,
        config.population_size * (result.generations + 1));
}

TEST(GeneticAlgorithmIntegrationTest, RealStrategiesAreReproducible) {
    ga::GAConfig config;

    config.population_size = 10;
    config.max_stagnation_generations = 3;
    config.seed = 42;

    auto algorithm = MakeRealAlgorithm(config);

    const auto first = algorithm->Run();
    const auto repeated = algorithm->Run();

    const auto independent =
        MakeRealAlgorithm(config)->Run();

    ExpectEqualResults(first, repeated);
    ExpectEqualResults(first, independent);
}

}  // namespace
