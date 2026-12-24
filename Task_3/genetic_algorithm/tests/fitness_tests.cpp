#include "ga/life_fitness.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <initializer_list>
#include <random>
#include <stdexcept>
#include <utility>

namespace ga {
namespace {

using Cell = std::pair<std::size_t, std::size_t>;

life::Field MakeField(std::initializer_list<Cell> cells) {
    life::Field field;

    for (const auto& [row, col] : cells) {
        field.set(life::CellIndex(row, col));
    }

    return field;
}

life::Field Blinker() {
    return MakeField({{20, 19}, {20, 20}, {20, 21}});
}

life::Field RPentomino() {
    return MakeField({{20, 21}, {20, 22}, {21, 20}, {21, 21}, {22, 21}});
}

void ExpectFitness(const FitnessResult& result,
                   std::size_t criterion,
                   bool valid,
                   std::size_t penalized) {
    EXPECT_EQ(result.criterion, criterion);
    EXPECT_EQ(result.valid, valid);
    EXPECT_EQ(result.penalized_fitness, penalized);
}

// На соседних шагах число живых клеток различается
TEST(LifeFitnessTest, DefaultConfiguration) {
    const auto field = RPentomino();

    ExpectFitness(LifeFitness(99).Evaluate(field), 71, true, 71);
    ExpectFitness(LifeFitness(100).Evaluate(field), 77, true, 77);
    ExpectFitness(LifeFitness(101).Evaluate(field), 80, true, 80);

    ExpectFitness(LifeFitness().Evaluate(field), 77, true, 77);
}

// Проверка настраиваемого количества шагов
TEST(LifeFitnessTest, CustomStepCount) {
    life::Field full;
    full.set();

    // После первого шага остаются четыре угловые клетки
    ExpectFitness(LifeFitness(1).Evaluate(full), 4, true, 4);

    // После второго шага поле пустое
    ExpectFitness(LifeFitness(2).Evaluate(full), 0, false, 2501);
}

// Проверка некорректного количества шагов
TEST(LifeFitnessTest, ZeroStepCountRejected) {
    EXPECT_THROW(LifeFitness(0), std::invalid_argument);
}

TEST(LifeFitnessTest, NegativeStepCountRejected) {
    EXPECT_THROW(LifeFitness(-1), std::invalid_argument);
}

// Пустое поле является недопустимым решением
TEST(LifeFitnessTest, EmptyFieldIsInvalid) {
    ExpectFitness(LifeFitness().Evaluate(life::Field{}), 0, false, 2501);
}

// Стационарный блок получает штраф
TEST(LifeFitnessTest, StillLifeBlockIsInvalid) {
    const auto field = MakeField({{20, 20}, {20, 21}, {21, 20}, {21, 21}});

    ExpectFitness(LifeFitness().Evaluate(field), 4, false, 2505);
}

// Мигалка меняет конфигурацию при неизменном числе клеток
TEST(LifeFitnessTest, BlinkerIsValid) {
    ExpectFitness(LifeFitness().Evaluate(Blinker()), 3, true, 3);
}

// Глайдер остаётся нестационарным после 100 шагов
TEST(LifeFitnessTest, GliderIsValid) {
    const auto field = MakeField({{2, 3}, {3, 4}, {4, 2}, {4, 3}, {4, 4}});

    ExpectFitness(LifeFitness().Evaluate(field), 5, true, 5);
}

// Одиночная клетка погибает и поле становится стационарным
TEST(LifeFitnessTest, SingleCellBecomesStationary) {
    const auto field = MakeField({{20, 20}});

    ExpectFitness(LifeFitness().Evaluate(field), 0, false, 2501);
}

// Полностью заполненное поле становится стационарным
TEST(LifeFitnessTest, FullFieldBecomesStationary) {
    life::Field full;
    full.set();

    ExpectFitness(LifeFitness().Evaluate(full), 0, false, 2501);
}

// Допустимое решение получает лучшую оценку со штрафом
TEST(LifeFitnessTest, ValidSolutionIsPreferredToInvalid) {
    const LifeFitness fitness;

    const auto valid = fitness.Evaluate(Blinker());
    const auto invalid = fitness.Evaluate(life::Field{});

    ASSERT_TRUE(valid.valid);
    ASSERT_FALSE(invalid.valid);

    EXPECT_GT(valid.criterion, invalid.criterion);
    EXPECT_LT(valid.penalized_fitness, invalid.penalized_fitness);
}

// Проверка неизменности исходной хромосомы
TEST(LifeFitnessTest, InputFieldIsUnchanged) {
    auto field = RPentomino();
    const auto original = field;

    ExpectFitness(LifeFitness().Evaluate(field), 77, true, 77);
    EXPECT_EQ(field, original);
}

// Повторные вызовы возвращают одинаковую оценку
TEST(LifeFitnessTest, RepeatedEvaluationIsDeterministic) {
    const LifeFitness fitness;
    const auto field = RPentomino();

    const auto first = fitness.Evaluate(field);

    ExpectFitness(fitness.Evaluate(life::Field{}), 0, false, 2501);

    const auto second = fitness.Evaluate(field);

    ExpectFitness(second, first.criterion, first.valid, first.penalized_fitness);
}

// Проверка вызова через абстрактный интерфейс
TEST(LifeFitnessTest, EvaluationThroughInterface) {
    const LifeFitness fitness;
    const IFitness& interface = fitness;

    ExpectFitness(interface.Evaluate(Blinker()), 3, true, 3);
}

// Проверяем интеграцию функции оценки и движка клеточного автомата
TEST(LifeFitnessTest, MatchesDirectSimulation) {
    const LifeFitness fitness;
    const life::LifeEngine engine;

    std::mt19937 generator(42);

    const std::array<double, 5> densities = {
        0.01, 0.1, 0.25, 0.5, 0.75
    };

    for (double density : densities) {
        std::bernoulli_distribution alive(density);

        for (int sample = 0; sample < 5; ++sample) {
            SCOPED_TRACE(::testing::Message()
                         << "density = " << density << ", sample = " << sample);

            life::Field field;

            for (std::size_t i = 0; i < field.size(); ++i) {
                field[i] = alive(generator);
            }

            const auto current = engine.Simulate(field, 100);
            const auto next = engine.Step(current);

            const auto criterion = current.count();
            const bool valid = current != next;
            const auto penalized = valid ? criterion : criterion + 2501;

            ExpectFitness(fitness.Evaluate(field), criterion, valid, penalized);
        }
    }
}

}  // namespace
}  // namespace ga
