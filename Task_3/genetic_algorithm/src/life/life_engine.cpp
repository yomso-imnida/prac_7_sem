#include "life/life_engine.hpp"

#include <array>
#include <cstdint>
#include <limits>
#include <utility>

namespace life {
namespace {

using Row = std::uint64_t;
using Rows = std::array<Row, kFieldHeight>;

constexpr std::size_t kRowBits = std::numeric_limits<Row>::digits;
static_assert(kFieldWidth > 0 && kFieldWidth <= kRowBits);

constexpr Row kRowMask = std::numeric_limits<Row>::max() >> (kRowBits - kFieldWidth);

// Преобразование битового вектора в массив строк
Rows ToRows(const Field& field) {
    Rows rows{};

    for (std::size_t row = 0; row < kFieldHeight; ++row) {
        for (std::size_t col = 0; col < kFieldWidth; ++col) {
            rows[row] |= static_cast<Row>(field[CellIndex(row, col)]) << col;
        }
    }

    return rows;
}

// Обратное преобразование массива строк в битовый вектор
Field ToField(const Rows& rows) {
    Field field;

    for (std::size_t row = 0; row < kFieldHeight; ++row) {
        for (std::size_t col = 0; col < kFieldWidth; ++col) {
            field[CellIndex(row, col)] = (rows[row] >> col) & Row{1};
        }
    }

    return field;
}

// Побитовый подсчёт количества живых соседей
struct NeighborCounts {
    Row ones = 0;
    Row twos = 0;
    Row fours = 0;
    Row eights = 0;

    // Каждый бит маски добавляется к счётчику своего столбца
    void Add(Row mask) {
        const Row carryToTwos = ones & mask;
        ones ^= mask;

        const Row carryToFours = twos & carryToTwos;
        twos ^= carryToTwos;

        const Row carryToEights = fours & carryToFours;
        fours ^= carryToFours;
        eights ^= carryToEights;
    }
};

// Вычисление следующего состояния одной строки
Row NextRow(Row above, Row current, Row below) {
    NeighborCounts counts;

    counts.Add(above << 1);
    counts.Add(above);
    counts.Add(above >> 1);

    counts.Add(current << 1);
    counts.Add(current >> 1);

    counts.Add(below << 1);
    counts.Add(below);
    counts.Add(below >> 1);

    // Для двух и трёх соседей совпадают все разряды, кроме младшего
    const Row twoOrThree = counts.twos & ~counts.fours & ~counts.eights;
    const Row exactlyTwo = twoOrThree & ~counts.ones;
    const Row exactlyThree = twoOrThree & counts.ones;

    return (exactlyThree | (current & exactlyTwo)) & kRowMask;
}

// Вычисление следующего состояния всего поля
void NextState(const Rows& current, Rows& next) {
    for (std::size_t row = 0; row < kFieldHeight; ++row) {
        const Row above = row == 0 ? 0 : current[row - 1];
        const Row below = row + 1 == kFieldHeight ? 0 : current[row + 1];

        next[row] = NextRow(above, current[row], below);
    }
}

}  // namespace

Field LifeEngine::Step(const Field& field) const {
    return Simulate(field, 1);
}

Field LifeEngine::Simulate(const Field& field, std::size_t steps) const {
    if (steps == 0) {
        return field;
    }

    Rows first = ToRows(field);
    Rows second{};

    Rows* current = &first;
    Rows* next = &second;

    for (std::size_t step = 0; step < steps; ++step) {
        NextState(*current, *next);

        // Досрочное завершение для стационарной конфигурации
        if (*next == *current) {
            break;
        }

        // Меняем роли буферов без копирования строк
        std::swap(current, next);
    }

    return ToField(*current);
}

}  // namespace life
