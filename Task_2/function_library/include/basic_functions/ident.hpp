#pragma once

#include "function.hpp"

#include <any>
#include <stdexcept>

// Создаёт тождественную функцию f(x) = x
inline TFunction CreateIdent(const std::any& params) {
    if (params.has_value()) {
        throw std::invalid_argument("Ident does not accept parameters");
    }
    return TFunction(
        [](double x) { return x; },
        [](double) { return 1.0; },
        "x");
}
