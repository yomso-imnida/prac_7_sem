#pragma once

#include <bitset>
#include <cassert>
#include <cstddef>

namespace life {

inline constexpr std::size_t kFieldWidth = 50;
inline constexpr std::size_t kFieldHeight = 50;
inline constexpr std::size_t kFieldSize = kFieldWidth * kFieldHeight;

using Field = std::bitset<kFieldSize>;

[[nodiscard]] constexpr std::size_t CellIndex(std::size_t row, std::size_t col) {
    assert(row < kFieldHeight && col < kFieldWidth);
    return row * kFieldWidth + col;
}

}  // namespace life
