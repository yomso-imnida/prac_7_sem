#pragma once

#include "function.hpp"

#include <stdexcept>
#include <type_traits>

// Создаёт сумму двух функций
TFunction operator+(const TFunction& lhs, const TFunction& rhs);

// Создаёт разность двух функций
TFunction operator-(const TFunction& lhs, const TFunction& rhs);

// Создаёт произведение двух функций
TFunction operator*(const TFunction& lhs, const TFunction& rhs);

// Создаёт частное двух функций
TFunction operator/(const TFunction& lhs, const TFunction& rhs);

namespace detail {

// Проверяет, является ли тип объектом TFunction
template <typename T>
inline constexpr bool IsFunction =
    std::is_same_v<std::decay_t<T>, TFunction>;

// Разрешает шаблон только при одном операнде TFunction
template <typename L, typename R>
inline constexpr bool HasExactlyOneFunction =
    IsFunction<L> != IsFunction<R>;

} // namespace detail

// Запрещает сложение функции с неподдерживаемым типом
template <typename L, typename R,
          std::enable_if_t<detail::HasExactlyOneFunction<L, R>, int> = 0>
TFunction operator+(const L&, const R&) {
    throw std::logic_error("Unsupported operand types for operator +");
}

// Запрещает вычитание функции и неподдерживаемого типа
template <typename L, typename R,
          std::enable_if_t<detail::HasExactlyOneFunction<L, R>, int> = 0>
TFunction operator-(const L&, const R&) {
    throw std::logic_error("Unsupported operand types for operator -");
}

// Запрещает умножение функции на неподдерживаемый тип
template <typename L, typename R,
          std::enable_if_t<detail::HasExactlyOneFunction<L, R>, int> = 0>
TFunction operator*(const L&, const R&) {
    throw std::logic_error("Unsupported operand types for operator *");
}

// Запрещает деление функции и неподдерживаемого типа
template <typename L, typename R,
          std::enable_if_t<detail::HasExactlyOneFunction<L, R>, int> = 0>
TFunction operator/(const L&, const R&) {
    throw std::logic_error("Unsupported operand types for operator /");
}
