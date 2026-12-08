#pragma once

#include "basic_functions/format_utils.hpp"
#include "function.hpp"

#include <any>
#include <cmath>
#include <stdexcept>
#include <string>

// Создаёт степенную функцию f(x) = x^n
inline TFunction CreatePower(const std::any& params) {
    const auto* exponent = std::any_cast<double>(&params);
    if (!exponent || !std::isfinite(*exponent)) {
        throw std::invalid_argument("Power requires a finite double");
    }

    const double n = *exponent;
    const std::string nString = detail::FormatDouble(n);
    const std::string representation = n < 0.0
        ? "x^(" + nString + ")"
        : "x^" + nString;

    // Степени 0 и 1 выделяем, чтобы производные в нуле были корректными
    if (n == 0.0) {
        return TFunction(
            [](double) { return 1.0; },
            [](double) { return 0.0; },
            representation);
    }
    if (n == 1.0) {
        return TFunction(
            [](double x) { return x; },
            [](double) { return 1.0; },
            representation);
    }
    return TFunction(
        [n](double x) { return std::pow(x, n); },
        [n](double x) { return n * std::pow(x, n - 1.0); },
        representation);
}
