#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <iomanip>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

#include "io/field_io.hpp"
#include "life/field.hpp"
#include "life/life_engine.hpp"
#include "visualization/visualizer.hpp"

namespace {

using namespace std::chrono_literals;

// Горизонтальный осциллятор в центре поля
life::Field MakeBlinker() {
    life::Field field;
    field.set(life::CellIndex(25, 24));
    field.set(life::CellIndex(25, 25));
    field.set(life::CellIndex(25, 26));
    return field;
}

// Вертикальное состояние осциллятора
life::Field MakeVerticalBlinker() {
    life::Field field;
    field.set(life::CellIndex(24, 25));
    field.set(life::CellIndex(25, 25));
    field.set(life::CellIndex(26, 25));
    return field;
}

// Стационарная конфигурация из четырёх клеток
life::Field MakeBlock() {
    life::Field field;
    field.set(life::CellIndex(24, 24));
    field.set(life::CellIndex(24, 25));
    field.set(life::CellIndex(25, 24));
    field.set(life::CellIndex(25, 25));
    return field;
}

// Формирование ожидаемого номера шага
std::string ExpectedHeader(std::size_t step) {
    std::ostringstream stream;
    stream << "Step: " << std::setfill('0') << std::setw(3)
           << step << "/100\n";
    return stream.str();
}

// Формирование ожидаемого кадра без очистки экрана
std::string ExpectedFrame(
    const life::Field& field,
    std::size_t step) {
    return "\x1b[H" + ExpectedHeader(step) +
           io::FormatField(field) + "\x1b[52;1H";
}

// Подсчёт вхождений управляющей последовательности
std::size_t CountOccurrences(
    std::string_view text,
    std::string_view pattern) {
    std::size_t count = 0;
    std::size_t position = 0;

    while ((position = text.find(pattern, position)) !=
           std::string_view::npos) {
        ++count;
        position += pattern.size();
    }

    return count;
}

// Буфер для проверки количества сбросов вывода
class CountingBuffer : public std::stringbuf {
public:
    std::size_t flush_count = 0;

protected:
    int sync() override {
        ++flush_count;
        return std::stringbuf::sync();
    }
};

// Буфер, имитирующий ошибку при сбросе вывода
class FailingFlushBuffer : public std::stringbuf {
protected:
    int sync() override {
        return -1;
    }
};

// Проверка всех промежуточных состояний и конечного кадра
TEST(VisualizerTest, DisplaysAllStatesInOrder) {
    std::ostringstream output;

    life::Field initial = MakeBlinker();
    initial.set(life::CellIndex(10, 10));

    const visualization::Visualizer visualizer(
        output, [](auto) {});

    visualizer.Run(initial);

    life::LifeEngine engine;
    std::string expected = "\x1b[2J";
    life::Field field = initial;

    for (std::size_t step = 0; step <= 100; ++step) {
        expected += ExpectedFrame(field, step);

        if (step < 100) {
            field = engine.Step(field);
        }
    }

    EXPECT_EQ(output.str(), expected);
    EXPECT_EQ(field, engine.Simulate(initial, 100));

    const std::string last_frame = ExpectedFrame(
        engine.Simulate(initial, 100), 100);

    const std::string actual = output.str();

    ASSERT_GE(actual.size(), last_frame.size());
    EXPECT_EQ(
        actual.substr(actual.size() - last_frame.size()),
        last_frame);
}

// Проверка чередования горизонтального и вертикального состояний
TEST(VisualizerTest, OscillatorAlternates) {
    std::ostringstream output;
    const auto horizontal = MakeBlinker();
    const auto vertical = MakeVerticalBlinker();

    const visualization::Visualizer visualizer(
        output, [](auto) {});

    visualizer.Run(horizontal);

    std::string expected = "\x1b[2J";

    for (std::size_t step = 0; step <= 100; ++step) {
        expected += ExpectedFrame(
            step % 2 == 0 ? horizontal : vertical,
            step);
    }

    EXPECT_EQ(output.str(), expected);
}

// Стационарное поле не приводит к досрочному завершению
TEST(VisualizerTest, StationaryFieldDisplaysEveryFrame) {
    std::ostringstream output;
    const auto field = MakeBlock();

    const visualization::Visualizer visualizer(
        output, [](auto) {});

    visualizer.Run(field);

    std::string expected = "\x1b[2J";

    for (std::size_t step = 0; step <= 100; ++step) {
        expected += ExpectedFrame(field, step);
    }

    EXPECT_EQ(output.str(), expected);
}

// Пустое поле также отображается 101 раз
TEST(VisualizerTest, EmptyFieldDisplaysEveryFrame) {
    std::ostringstream output;
    const life::Field field;

    const visualization::Visualizer visualizer(
        output, [](auto) {});

    visualizer.Run(field);

    std::string expected = "\x1b[2J";

    for (std::size_t step = 0; step <= 100; ++step) {
        expected += ExpectedFrame(field, step);
    }

    EXPECT_EQ(output.str(), expected);
}

// Начальное поле не изменяется во время моделирования
TEST(VisualizerTest, DoesNotModifyInitialField) {
    std::ostringstream output;
    life::Field field = MakeBlinker();
    field.set(life::CellIndex(3, 5));

    const auto original = field;

    const visualization::Visualizer visualizer(
        output, [](auto) {});

    visualizer.Run(field);

    EXPECT_EQ(field, original);
}

// Проверка ANSI-последовательностей и сброса каждого кадра
TEST(VisualizerTest, WritesAnsiSequencesAndFlushesAllFrames) {
    CountingBuffer buffer;
    std::ostream output(&buffer);

    const visualization::Visualizer visualizer(
        output, [](auto) {});

    visualizer.Run(MakeBlinker());

    const std::string text = buffer.str();

    EXPECT_EQ(CountOccurrences(text, "\x1b[2J"), 1u);
    EXPECT_EQ(CountOccurrences(text, "\x1b[H"), 101u);
    EXPECT_EQ(CountOccurrences(text, "\x1b[52;1H"), 101u);
    EXPECT_EQ(CountOccurrences(text, "\n"), 101u * 50u);
    EXPECT_EQ(buffer.flush_count, 101u);

    EXPECT_EQ(text.find("\x1b[2J\x1b[H"), 0u);

    ASSERT_GE(text.size(), 7u);
    EXPECT_EQ(text.substr(text.size() - 7), "\x1b[52;1H");
}

// Задержка выполняется только между двумя кадрами
TEST(VisualizerTest, WaitsOnlyBetweenFrames) {
    CountingBuffer buffer;
    std::ostream output(&buffer);
    const auto field = MakeBlinker();

    testing::MockFunction<void(std::chrono::milliseconds)> delay;
    std::size_t calls = 0;

    EXPECT_CALL(delay, Call(500ms))
        .Times(100)
        .WillRepeatedly([&](std::chrono::milliseconds) {
            const std::string text = buffer.str();

            EXPECT_EQ(
                CountOccurrences(text, "\x1b[H"),
                calls + 1);

            EXPECT_EQ(buffer.flush_count, calls + 1);

            EXPECT_NE(
                text.find(ExpectedHeader(calls)),
                std::string::npos);

            ++calls;
        });

    const visualization::Visualizer visualizer(
        output, delay.AsStdFunction());

    visualizer.Run(field);

    EXPECT_EQ(calls, 100u);
    EXPECT_EQ(buffer.flush_count, 101u);

    EXPECT_NE(
        buffer.str().find(ExpectedHeader(100)),
        std::string::npos);
}

// Пустая функция задержки отклоняется конструктором
TEST(VisualizerTest, RejectsEmptyDelay) {
    std::ostringstream output;

    const visualization::Visualizer::DelayFunction empty_delay;

    EXPECT_THROW(
        visualization::Visualizer(output, empty_delay),
        std::invalid_argument);
}

// Ошибка записи прекращает моделирование до первой задержки
TEST(VisualizerTest, WriteFailureStopsBeforeDelay) {
    std::ostringstream output;
    output.setstate(std::ios::badbit);

    testing::MockFunction<void(std::chrono::milliseconds)> delay;

    EXPECT_CALL(delay, Call(testing::_)).Times(0);

    const visualization::Visualizer visualizer(
        output, delay.AsStdFunction());

    EXPECT_THROW(
        visualizer.Run(MakeBlinker()),
        std::runtime_error);
}

// Ошибка сброса потока также прекращает моделирование
TEST(VisualizerTest, FlushFailureStopsBeforeDelay) {
    FailingFlushBuffer buffer;
    std::ostream output(&buffer);

    testing::MockFunction<void(std::chrono::milliseconds)> delay;

    EXPECT_CALL(delay, Call(testing::_)).Times(0);

    const visualization::Visualizer visualizer(
        output, delay.AsStdFunction());

    EXPECT_THROW(
        visualizer.Run(MakeBlinker()),
        std::runtime_error);
}

// Ошибка после начального кадра прекращает дальнейший вывод
TEST(VisualizerTest, FailureAfterFirstFrameStopsExecution) {
    std::ostringstream output;

    testing::MockFunction<void(std::chrono::milliseconds)> delay;

    EXPECT_CALL(delay, Call(500ms))
        .Times(1)
        .WillOnce([&](std::chrono::milliseconds) {
            output.setstate(std::ios::badbit);
        });

    const visualization::Visualizer visualizer(
        output, delay.AsStdFunction());

    EXPECT_THROW(
        visualizer.Run(MakeBlinker()),
        std::runtime_error);

    EXPECT_EQ(
        CountOccurrences(output.str(), "\x1b[H"), 1u);
}

// Исключение из функции задержки не подавляется
TEST(VisualizerTest, DelayExceptionPropagates) {
    std::ostringstream output;
    const auto field = MakeBlinker();

    const visualization::Visualizer visualizer(
        output, [](auto) {
            throw std::logic_error("Delay failed");
        });

    EXPECT_THROW(visualizer.Run(field), std::logic_error);

    EXPECT_EQ(
        output.str(),
        "\x1b[2J" + ExpectedFrame(field, 0));
}

}  // namespace
