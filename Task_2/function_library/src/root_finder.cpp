#include "root_finder.hpp"

#include <cmath>
#include <stdexcept>

namespace {

// Проверяет входные параметры до начала вычислений
void ValidateParameters(double x0, double step, int iterations) {
    if (!std::isfinite(x0)) {
        throw std::invalid_argument("Initial guess must be finite");
    }

    if (!std::isfinite(step) || step <= 0.0) {
        throw std::invalid_argument(
            "Gradient descent step must be finite and positive");
    }

    if (iterations < 0) {
        throw std::invalid_argument(
            "Number of iterations must be non-negative");
    }
}

} // namespace

// Выполняет ровно заданное количество шагов градиентного спуска
// Минимизируемая функция потерь: L(x) = 0.5 * f(x)^2
// Производная потерь: L'(x) = f(x) * f'(x)
double FindRoot(const TFunction& function,
                double x0,
                double step,
                int iterations) {
    ValidateParameters(x0, step, iterations);

    double x = x0;

    for (int i = 0; i < iterations; ++i) {
        const double value = function(x);
        const double derivative = function.GetDeriv(x);

        x = x - step * value * derivative;
    }

    return x;
}
