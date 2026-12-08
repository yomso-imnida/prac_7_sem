#pragma once

#include "basic_functions/format_utils.hpp"
#include "function.hpp"

#include <any>
#include <cmath>
#include <stdexcept>

// Создаёт функцию-константу f(x) = c
inline TFunction CreateConstant(const std::any& params) {
    const auto* value = std::any_cast<double>(&params);
    if (!value || !std::isfinite(*value)) {
        throw std::invalid_argument("Constant requires a finite double");
    }

    const double c = *value; // Сохраняем число независимо от времени жизни params
    return TFunction(
        [c](double) { return c; },
        [](double) { return 0.0; },
        detail::FormatDouble(c));
}
