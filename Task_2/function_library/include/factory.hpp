#pragma once

#include "function.hpp"

#include <any>
#include <cmath>
#include <functional>
#include <initializer_list>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_map>

namespace detail {

// Разрешает числовые параметры, исключая bool и символьные типы
template <typename T>
inline constexpr bool IsNumericParameter =
    std::is_arithmetic_v<std::decay_t<T>> &&
    !std::is_same_v<std::decay_t<T>, bool> &&
    !std::is_same_v<std::decay_t<T>, char> &&
    !std::is_same_v<std::decay_t<T>, signed char> &&
    !std::is_same_v<std::decay_t<T>, unsigned char> &&
    !std::is_same_v<std::decay_t<T>, wchar_t> &&
    !std::is_same_v<std::decay_t<T>, char16_t> &&
    !std::is_same_v<std::decay_t<T>, char32_t>;

} // namespace detail

// Хранит зарегистрированные создатели математических функций
class FunctionFactory {
public:
    using Creator = std::function<TFunction(const std::any&)>;
    using FunctionPtr = std::unique_ptr<const TFunction>;

    // Регистрирует создатель под указанным именем
    void Register(std::string type, Creator creator);

    // Создаёт функцию без параметров
    FunctionPtr Create(const std::string& type) const;

    // Создаёт функцию с параметром произвольного типа
    FunctionPtr Create(const std::string& type, const std::any& params) const;

    // Преобразует список чисел в вектор коэффициентов
    FunctionPtr Create(const std::string& type,
                       std::initializer_list<double> params) const;

    // Преобразует числовой параметр в double
    template <typename Number,
              std::enable_if_t<detail::IsNumericParameter<Number>, int> = 0>
    FunctionPtr Create(const std::string& type, Number param) const {
        if constexpr (std::is_same_v<std::decay_t<Number>, long double>) {
            // Не допускаем переполнения при приведении long double к double
            const long double limit =
                static_cast<long double>(std::numeric_limits<double>::max());

            if (std::isfinite(param) && (param > limit || param < -limit)) {
                throw std::invalid_argument(
                    "Numeric parameter is out of double range");
            }
        }

        return Create(type, std::any{static_cast<double>(param)});
    }

private:
    std::unordered_map<std::string, Creator> creators_;
};
