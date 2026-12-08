#include "function.hpp"

#include <stdexcept>
#include <utility>

// Создаёт функцию и проверяет наличие обоих функторов
TFunction::TFunction(Evaluator value,
                     Evaluator derivative,
                     std::string representation)
    : value_(std::move(value)),
      derivative_(std::move(derivative)),
      representation_(std::move(representation)) {
    // Пустой функтор нельзя будет вызвать для вычисления
    if (!value_ || !derivative_) {
        throw std::invalid_argument(
            "Function evaluators must not be empty");
    }
}

// Вычисляет значение функции через сохранённый функтор
double TFunction::operator()(double x) const {
    return value_(x);
}

// Вычисляет производную через сохранённый функтор
double TFunction::GetDeriv(double x) const {
    return derivative_(x);
}

// Возвращает сохранённое строковое представление
std::string TFunction::ToString() const {
    return representation_;
}
