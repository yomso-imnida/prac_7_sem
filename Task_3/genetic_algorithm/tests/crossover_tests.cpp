#include "ga/two_point_crossover.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <random>
#include <utility>

namespace ga {
namespace {

// Создание полностью заполненного поля
life::Field FullField() {
    life::Field field;
    field.set();

    return field;
}

// Создание двух различных родительских хромосом
std::pair<life::Field, life::Field> MakePatternedParents() {
    life::Field first;
    life::Field second;

    for (std::size_t i = 0; i < life::kFieldSize; ++i) {
        first[i] = i % 3 == 0 || i % 7 == 0;
        second[i] = i % 5 == 0 || i % 2 != 0;
    }

    return {first, second};
}

// Подсчёт переходов между нулями и единицами
std::size_t CountTransitions(const life::Field& field) {
    std::size_t transitions = 0;

    for (std::size_t i = 1; i < field.size(); ++i) {
        if (field[i] != field[i - 1]) {
            ++transitions;
        }
    }

    return transitions;
}

class TwoPointCrossoverTest : public ::testing::Test {
protected:
    TwoPointCrossover crossover;
    std::mt19937 generator{42};
};

// Скрещивание создаёт двух потомков заданной длины
TEST_F(TwoPointCrossoverTest, ProducesTwoChildren) {
    const auto [first, second] = MakePatternedParents();

    const ICrossover& interface = crossover;

    const auto [firstChild, secondChild] =
        interface.Cross(first, second, generator);

    EXPECT_EQ(firstChild.size(), 2500u);
    EXPECT_EQ(secondChild.size(), 2500u);
}

// Родительские хромосомы не изменяются
TEST_F(TwoPointCrossoverTest, ParentsAreUnchanged) {
    auto [first, second] = MakePatternedParents();

    const auto originalFirst = first;
    const auto originalSecond = second;

    const auto children = crossover.Cross(first, second, generator);

    EXPECT_EQ(children.first.size(), life::kFieldSize);
    EXPECT_EQ(first, originalFirst);
    EXPECT_EQ(second, originalSecond);
}

// Потомки являются независимыми объектами
TEST_F(TwoPointCrossoverTest, ChildrenAreIndependent) {
    const auto [first, second] = MakePatternedParents();

    const auto originalFirst = first;
    const auto originalSecond = second;

    auto [firstChild, secondChild] =
        crossover.Cross(first, second, generator);

    const auto originalSecondChild = secondChild;

    firstChild.flip();

    EXPECT_EQ(secondChild, originalSecondChild);
    EXPECT_EQ(first, originalFirst);
    EXPECT_EQ(second, originalSecond);
}

// Одинаковые родители дают одинаковых потомков
TEST_F(TwoPointCrossoverTest, IdenticalParentsProduceIdenticalChildren) {
    const auto [first, second] = MakePatternedParents();

    const life::Field copy = first;

    const auto [firstChild, secondChild] =
        crossover.Cross(first, copy, generator);

    EXPECT_EQ(firstChild, first);
    EXPECT_EQ(secondChild, first);
}

// Один родитель может быть передан дважды
TEST_F(TwoPointCrossoverTest, SameParentCanBePassedTwice) {
    const auto [first, second] = MakePatternedParents();

    const auto [firstChild, secondChild] =
        crossover.Cross(first, first, generator);

    EXPECT_EQ(firstChild, first);
    EXPECT_EQ(secondChild, first);
}

// Пустые родители дают пустых потомков
TEST_F(TwoPointCrossoverTest, EmptyParentsProduceEmptyChildren) {
    const life::Field first;
    const life::Field second;

    const auto [firstChild, secondChild] =
        crossover.Cross(first, second, generator);

    EXPECT_TRUE(firstChild.none());
    EXPECT_TRUE(secondChild.none());
}

// Заполненные родители дают заполненных потомков
TEST_F(TwoPointCrossoverTest, FullParentsProduceFullChildren) {
    const auto first = FullField();
    const auto second = FullField();

    const auto [firstChild, secondChild] =
        crossover.Cross(first, second, generator);

    EXPECT_TRUE(firstChild.all());
    EXPECT_TRUE(secondChild.all());
}

// Обменивается ровно один непрерывный участок
TEST_F(TwoPointCrossoverTest, ExchangesExactlyOneContiguousSegment) {
    const life::Field first;
    const auto second = FullField();

    const auto [firstChild, secondChild] =
        crossover.Cross(first, second, generator);

    EXPECT_EQ(CountTransitions(firstChild), 2u);
    EXPECT_EQ(CountTransitions(secondChild), 2u);
}

// Точки разреза различны и находятся внутри хромосомы
TEST_F(TwoPointCrossoverTest, CutPointsAreDistinctAndInternal) {
    const life::Field first;
    const auto second = FullField();

    const auto [firstChild, secondChild] =
        crossover.Cross(first, second, generator);

    EXPECT_GT(firstChild.count(), 0u);
    EXPECT_LE(firstChild.count(), life::kFieldSize - 2);

    EXPECT_FALSE(firstChild[0]);
    EXPECT_FALSE(firstChild[life::kFieldSize - 1]);

    EXPECT_TRUE(secondChild[0]);
    EXPECT_TRUE(secondChild[life::kFieldSize - 1]);
}

// Оба потомка обмениваются одним и тем же участком
TEST_F(TwoPointCrossoverTest, ChildrenExchangeTheSameSegment) {
    const life::Field first;
    const auto second = FullField();

    const auto [firstChild, secondChild] =
        crossover.Cross(first, second, generator);

    EXPECT_EQ(secondChild, ~firstChild);
}

// В каждой позиции сохраняются оба родительских значения
TEST_F(TwoPointCrossoverTest, PreservesAllelesAtEachPosition) {
    const auto [first, second] = MakePatternedParents();

    const auto [firstChild, secondChild] =
        crossover.Cross(first, second, generator);

    for (std::size_t i = 0; i < life::kFieldSize; ++i) {
        const int parentSum =
            static_cast<int>(first[i]) + static_cast<int>(second[i]);

        const int childSum =
            static_cast<int>(firstChild[i]) +
            static_cast<int>(secondChild[i]);

        EXPECT_EQ(childSum, parentSum) << "bit = " << i;
    }
}

// Общее количество единиц сохраняется
TEST_F(TwoPointCrossoverTest, PreservesTotalNumberOfSetBits) {
    const auto [first, second] = MakePatternedParents();

    const auto [firstChild, secondChild] =
        crossover.Cross(first, second, generator);

    EXPECT_EQ(first.count() + second.count(),
              firstChild.count() + secondChild.count());
}

// Одинаковые seed обеспечивают воспроизводимость скрещивания
TEST_F(TwoPointCrossoverTest, SameSeedProducesSameChildren) {
    const auto [first, second] = MakePatternedParents();

    std::mt19937 firstGenerator(123);
    std::mt19937 secondGenerator(123);

    for (int run = 0; run < 100; ++run) {
        EXPECT_EQ(crossover.Cross(first, second, firstGenerator),
                  crossover.Cross(first, second, secondGenerator));
    }
}

// Повторные вызовы дают различные участки обмена
TEST_F(TwoPointCrossoverTest, RepeatedCrossoversProduceDifferentSegments) {
    const life::Field first;
    const auto second = FullField();

    const auto initial = crossover.Cross(first, second, generator);

    bool differentSegmentFound = false;

    for (int run = 0; run < 100; ++run) {
        const auto children = crossover.Cross(first, second, generator);

        if (children != initial) {
            differentSegmentFound = true;
            break;
        }
    }

    EXPECT_TRUE(differentSegmentFound);
}

// Проверяем точные границы полуоткрытого интервала
TEST_F(TwoPointCrossoverTest, UsesHalfOpenInterval) {
    const life::Field first;
    const auto second = FullField();

    std::mt19937 referenceGenerator(42);

    std::uniform_int_distribution<std::size_t> firstDistribution(
        1, life::kFieldSize - 1);

    std::uniform_int_distribution<std::size_t> secondDistribution(
        1, life::kFieldSize - 2);

    for (int run = 0; run < 100; ++run) {
        const auto a = firstDistribution(referenceGenerator);
        auto b = secondDistribution(referenceGenerator);

        if (b >= a) {
            ++b;
        }

        const auto left = std::min(a, b);
        const auto right = std::max(a, b);

        life::Field expected;

        for (std::size_t i = left; i < right; ++i) {
            expected.set(i);
        }

        const auto [firstChild, secondChild] =
            crossover.Cross(first, second, generator);

        EXPECT_EQ(firstChild, expected);
        EXPECT_EQ(secondChild, ~expected);
    }
}

// Проверка основных свойств при многократном скрещивании
TEST_F(TwoPointCrossoverTest, MultipleCrossoversPreserveInvariants) {
    const life::Field first;
    const auto second = FullField();

    for (int run = 0; run < 1000; ++run) {
        SCOPED_TRACE(run);

        const auto [firstChild, secondChild] =
            crossover.Cross(first, second, generator);

        EXPECT_GT(firstChild.count(), 0u);
        EXPECT_LE(firstChild.count(), life::kFieldSize - 2);

        EXPECT_EQ(CountTransitions(firstChild), 2u);
        EXPECT_EQ(CountTransitions(secondChild), 2u);

        EXPECT_FALSE(firstChild[0]);
        EXPECT_FALSE(firstChild[life::kFieldSize - 1]);

        EXPECT_TRUE(secondChild[0]);
        EXPECT_TRUE(secondChild[life::kFieldSize - 1]);

        EXPECT_EQ(secondChild, ~firstChild);

        EXPECT_TRUE(first.none());
        EXPECT_TRUE(second.all());
    }
}

}  // namespace
}  // namespace ga
