#include "life/life_engine.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <initializer_list>
#include <random>
#include <utility>

namespace life {
namespace {

using Cell = std::pair<std::size_t, std::size_t>;

// Создание поля по координатам живых клеток
Field MakeField(std::initializer_list<Cell> cells) {
    Field field;

    for (const auto& [row, col] : cells) {
        field.set(CellIndex(row, col));
    }

    return field;
}

// Создание глайдера
Field Glider(std::size_t row, std::size_t col) {
    return MakeField({{row, col + 1}, {row + 1, col + 2}, {row + 2, col},
                      {row + 2, col + 1}, {row + 2, col + 2}});
}

// Независимая поклеточная реализация для проверки движка
Field ReferenceStep(const Field& field) {
    constexpr int height = static_cast<int>(kFieldHeight);
    constexpr int width = static_cast<int>(kFieldWidth);

    Field result;

    for (int row = 0; row < height; ++row) {
        for (int col = 0; col < width; ++col) {
            int neighbors = 0;

            for (int dr = -1; dr <= 1; ++dr) {
                for (int dc = -1; dc <= 1; ++dc) {
                    if (dr == 0 && dc == 0) {
                        continue;
                    }

                    const int r = row + dr;
                    const int c = col + dc;

                    if (r >= 0 && r < height && c >= 0 && c < width) {
                        neighbors += field[r * width + c];
                    }
                }
            }

            const int index = row * width + col;

            result[index] = neighbors == 3 || (field[index] && neighbors == 2);
        }
    }

    return result;
}

// Проверка размера и начального состояния поля
TEST(FieldTest, SizeAndDefaultState) {
    const Field field;

    EXPECT_EQ(field.size(), 2500u);
    EXPECT_TRUE(field.none());
}

// Проверка индексации клеток
TEST(FieldTest, CellIndicesAreRowMajorAndUnique) {
    EXPECT_EQ(CellIndex(0, 0), 0u);
    EXPECT_EQ(CellIndex(0, 49), 49u);
    EXPECT_EQ(CellIndex(1, 0), 50u);
    EXPECT_EQ(CellIndex(49, 49), 2499u);

    Field visited;

    for (std::size_t row = 0; row < kFieldHeight; ++row) {
        for (std::size_t col = 0; col < kFieldWidth; ++col) {
            const auto index = CellIndex(row, col);

            ASSERT_LT(index, visited.size());
            ASSERT_FALSE(visited[index]);

            visited.set(index);
        }
    }

    EXPECT_TRUE(visited.all());
}

// Проверка выхода за границы поля в Debug
#ifndef NDEBUG
TEST(FieldDeathTest, InvalidCoordinatesTriggerAssert) {
    EXPECT_DEATH((void)CellIndex(kFieldHeight, 0), "");
    EXPECT_DEATH((void)CellIndex(0, kFieldWidth), "");
}
#endif

// Проверка независимости копий поля
TEST(FieldTest, CopyIsIndependent) {
    const Field original = MakeField({{0, 0}});

    Field copy = original;
    copy.flip(0);

    EXPECT_TRUE(original[0]);
    EXPECT_TRUE(copy.none());
}

class LifeEngineTest : public ::testing::Test {
protected:
    LifeEngine engine;
};

// Проверка всех возможных конфигураций участка 3x3
TEST_F(LifeEngineTest, All512LocalConfigurations) {
    for (unsigned pattern = 0; pattern < 512; ++pattern) {
        Field field;

        for (unsigned bit = 0; bit < 9; ++bit) {
            field[CellIndex(20 + bit / 3, 20 + bit % 3)] = (pattern >> bit) & 1u;
        }

        const auto center = CellIndex(21, 21);
        const bool alive = field[center];
        const auto neighbors = field.count() - alive;

        const bool expected = neighbors == 3 || (alive && neighbors == 2);

        const Field next = engine.Step(field);

        ASSERT_EQ(next[center], expected) << "pattern = " << pattern;
    }
}

// Пустое поле остаётся пустым
TEST_F(LifeEngineTest, EmptyFieldStaysEmpty) {
    EXPECT_TRUE(engine.Step(Field{}).none());
    EXPECT_TRUE(engine.Simulate(Field{}, 100).none());
}

// Изолированные клетки погибают
TEST_F(LifeEngineTest, IsolatedCellsDie) {
    const Field field = MakeField({{0, 0}, {24, 25}, {49, 49}});

    EXPECT_TRUE(engine.Step(field).none());
}

// На полностью заполненном поле сначала выживают только угловые клетки
TEST_F(LifeEngineTest, FullFieldLeavesOnlyCornersThenDies) {
    Field full;
    full.set();

    const Field corners = MakeField({{0, 0}, {0, 49}, {49, 0}, {49, 49}});

    EXPECT_EQ(engine.Step(full), corners);
    EXPECT_TRUE(engine.Simulate(full, 2).none());
    EXPECT_TRUE(engine.Simulate(full, 100).none());
}

// Проверка стационарных блоков в центре, на границах и в углах
TEST_F(LifeEngineTest, BlocksStayStillInCenterAtEdgesAndInCorners) {
    const std::array<std::size_t, 3> starts = {0, 24, 48};

    for (const auto row : starts) {
        for (const auto col : starts) {
            const Field block = MakeField({{row, col}, {row, col + 1},
                                           {row + 1, col}, {row + 1, col + 1}});

            EXPECT_EQ(engine.Step(block), block);
            EXPECT_EQ(engine.Simulate(block, 100), block);
        }
    }
}

// Проверка осциллятора с периодом 2
TEST_F(LifeEngineTest, BlinkerAlternatesEvenWhenPopulationSizeIsConstant) {
    const Field horizontal = MakeField({{10, 9}, {10, 10}, {10, 11}});
    const Field vertical = MakeField({{9, 10}, {10, 10}, {11, 10}});

    EXPECT_EQ(engine.Step(horizontal), vertical);
    EXPECT_EQ(engine.Step(vertical), horizontal);

    EXPECT_EQ(engine.Simulate(horizontal, 2), horizontal);
    EXPECT_EQ(engine.Simulate(horizontal, 100), horizontal);
    EXPECT_EQ(engine.Simulate(horizontal, 101), vertical);
}

// Проверка перемещения глайдера
TEST_F(LifeEngineTest, GliderMovesDiagonallyInFourSteps) {
    EXPECT_EQ(engine.Simulate(Glider(3, 8), 4), Glider(4, 9));
}

// Противоположные границы поля не соединены
TEST_F(LifeEngineTest, OppositeEdgesAreNotConnected) {
    const Field horizontal = MakeField({{10, 49}, {10, 0}, {10, 1}});
    const Field vertical = MakeField({{49, 10}, {0, 10}, {1, 10}});

    EXPECT_TRUE(engine.Step(horizontal).none());
    EXPECT_TRUE(engine.Step(vertical).none());
}

// Биты за правой границей не должны влиять на следующие шаги
TEST_F(LifeEngineTest, OutsideRightColumnCannotAffectLaterSteps) {
    const Field line = MakeField({{10, 49}, {11, 49}, {12, 49}});

    EXPECT_EQ(engine.Step(line), MakeField({{11, 48}, {11, 49}}));
    EXPECT_TRUE(engine.Simulate(line, 2).none());
}

// Проверка поведения глайдера при достижении границы
TEST_F(LifeEngineTest, GliderReachesBoundary) {
    const Field start = Glider(43, 46);
    Field expected = start;

    for (std::size_t step = 1; step <= 20; ++step) {
        expected = ReferenceStep(expected);

        ASSERT_EQ(engine.Simulate(start, step), expected) << "step = " << step;
    }
}

// Проверка нулевого и одного шага, неизменности исходного поля
TEST_F(LifeEngineTest, ZeroAndOneStepsPreserveInput) {
    Field input = Glider(8, 9);
    const Field original = input;

    EXPECT_EQ(engine.Simulate(input, 0), original);
    EXPECT_EQ(engine.Simulate(input, 1), engine.Step(original));
    EXPECT_EQ(input, original);
}

// Проверка возможности разделить моделирование на несколько частей
TEST_F(LifeEngineTest, SimulationCanBeSplitIntoParts) {
    const Field start = Glider(2, 4);
    Field repeated = start;

    for (int i = 0; i < 100; ++i) {
        repeated = engine.Step(repeated);
    }

    const Field result = engine.Simulate(start, 100);

    EXPECT_EQ(result, repeated);
    EXPECT_EQ(result, engine.Simulate(engine.Simulate(start, 37), 63));
}

// Сравнение с поклеточной реализацией при разных плотностях заполнения
TEST_F(LifeEngineTest, MatchesIndependentReferenceAtDifferentDensities) {
    std::mt19937 generator(42);

    const std::array<double, 8> densities = {
        0.0, 0.01, 0.1, 0.25, 0.5, 0.75, 0.9, 1.0
    };

    const std::array<std::size_t, 5> checkpoints = {1, 2, 10, 100, 101};

    for (double density : densities) {
        std::bernoulli_distribution alive(density);

        for (int sample = 0; sample < 10; ++sample) {
            Field start;

            for (std::size_t i = 0; i < start.size(); ++i) {
                start[i] = alive(generator);
            }

            Field expected = start;
            std::size_t elapsed = 0;

            for (const auto steps : checkpoints) {
                while (elapsed < steps) {
                    expected = ReferenceStep(expected);
                    ++elapsed;
                }

                ASSERT_EQ(engine.Simulate(start, steps), expected)
                    << "density = " << density << ", sample = " << sample
                    << ", steps = " << steps;
            }
        }
    }
}

}  // namespace
}  // namespace life
