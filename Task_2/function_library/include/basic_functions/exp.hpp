#pragma once

#include "function.hpp"

#include <any>
#include <cmath>
#include <stdexcept>

// Создаёт экспоненту f(x) = exp(x)
inline TFunction CreateExp(const std::any& params) {
    if (params.has_value()) {
        throw std::invalid_argument("Exp does not accept parameters");
    }
    auto evaluator = [](double x) { return std::exp(x); };
    return TFunction(evaluator, evaluator, "exp(x)");
}
