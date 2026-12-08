#pragma once

#include "basic_functions/format_utils.hpp"
#include "function.hpp"

#include <any>
#include <cmath>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace detail {

// Вычисляет значение полинома по схеме Горнера
inline double EvaluatePolynomial(const std::vector<double>& coefficients, double x) {
    double value = coefficients.back();
    for (std::size_t i = coefficients.size() - 1; i > 0; --i) {
        value = value * x + coefficients[i - 1];
    }
    return value;
}

// Вычисляет производную по расширенной схеме Горнера
inline double EvaluatePolynomialDerivative(const std::vector<double>& coefficients, double x) {
    if (coefficients.size() == 1) {
        return 0.0;
    }
    if (coefficients.size() == 2 || x == 0.0) {
        return coefficients[1];
    }

    double b = coefficients.back();
    double d = b; // Первый шаг: d = 0 * x + b, без умножения на ноль
    for (std::size_t i = coefficients.size() - 2; i > 0; --i) {
        b = b * x + coefficients[i];
        d = d * x + b;
    }
    return d;
}

// Собирает строку полинома без нулевых слагаемых
inline std::string FormatPolynomial(const std::vector<double>& coefficients) {
    std::string result;
    for (std::size_t i = 0; i < coefficients.size(); ++i) {
        const double coefficient = coefficients[i];
        if (coefficient == 0.0) {
            continue;
        }

        const bool negative = std::signbit(coefficient);
        if (result.empty()) {
            if (negative) {
                result += "-";
            }
        } else {
            result += negative ? " - " : " + ";
        }

        const double magnitude = std::abs(coefficient);
        if (i == 0 || magnitude != 1.0) {
            result += FormatDouble(magnitude);
        }
        if (i > 0) {
            if (magnitude != 1.0) {
                result += "*";
            }
            result += "x";
            if (i > 1) {
                result += "^" + std::to_string(i);
            }
        }
    }
    return result.empty() ? "0" : result;
}

} // namespace detail

// Создаёт полином с коэффициентами в порядке возрастания степеней
inline TFunction CreatePolynomial(const std::any& params) {
    const auto* values = std::any_cast<std::vector<double>>(&params);
    if (!values || values->empty()) {
        throw std::invalid_argument("Polynomial requires non-empty coefficients");
    }
    for (double coefficient : *values) {
        if (!std::isfinite(coefficient)) {
            throw std::invalid_argument("Polynomial coefficients must be finite");
        }
    }

    std::vector<double> normalized = *values;
    // Удаляем только старшие нулевые коэффициенты
    while (normalized.size() > 1 && normalized.back() == 0.0) {
        normalized.pop_back();
    }

    const std::string representation = detail::FormatPolynomial(normalized);
    auto sharedCoefficients =
        std::make_shared<const std::vector<double>>(std::move(normalized));

    return TFunction(
        [sharedCoefficients](double x) {
            return detail::EvaluatePolynomial(*sharedCoefficients, x);
        },
        [sharedCoefficients](double x) {
            return detail::EvaluatePolynomialDerivative(*sharedCoefficients, x);
        },
        representation);
}
