#include "operators.hpp"

#include <memory>
#include <string>
#include <utility>

namespace {

using Operands = std::pair<TFunction, TFunction>;

// Формирует строку с явными скобками вокруг каждого операнда
std::string FormatExpression(const TFunction& lhs,
                             const TFunction& rhs, char operation) {
    const std::string left = lhs.ToString().empty() ? "<unnamed>" : lhs.ToString();
    const std::string right = rhs.ToString().empty() ? "<unnamed>" : rhs.ToString();
    return "((" + left + ") " + operation + " (" + right + "))";
}

} // namespace

// Создаёт сумму функций и производных
TFunction operator+(const TFunction& lhs, const TFunction& rhs) {
    auto operands = std::make_shared<const Operands>(lhs, rhs);

    return TFunction(
        [operands](double x) {
            return operands->first(x) + operands->second(x);
        },
        [operands](double x) {
            return operands->first.GetDeriv(x) + operands->second.GetDeriv(x);
        },
        FormatExpression(lhs, rhs, '+'));
}

// Создаёт разность функций и производных
TFunction operator-(const TFunction& lhs, const TFunction& rhs) {
    auto operands = std::make_shared<const Operands>(lhs, rhs);

    return TFunction(
        [operands](double x) {
            return operands->first(x) - operands->second(x);
        },
        [operands](double x) {
            return operands->first.GetDeriv(x) - operands->second.GetDeriv(x);
        },
        FormatExpression(lhs, rhs, '-'));
}

// Создаёт произведение с производной по правилу произведения
TFunction operator*(const TFunction& lhs, const TFunction& rhs) {
    auto operands = std::make_shared<const Operands>(lhs, rhs);

    return TFunction(
        [operands](double x) {
            return operands->first(x) * operands->second(x);
        },
        [operands](double x) {
            const double f = operands->first(x);
            const double g = operands->second(x);
            const double df = operands->first.GetDeriv(x);
            const double dg = operands->second.GetDeriv(x);
            return df * g + f * dg;
        },
        FormatExpression(lhs, rhs, '*'));
}

// Создаёт частное с производной по правилу деления
TFunction operator/(const TFunction& lhs, const TFunction& rhs) {
    auto operands = std::make_shared<const Operands>(lhs, rhs);

    return TFunction(
        [operands](double x) {
            return operands->first(x) / operands->second(x);
        },
        [operands](double x) {
            const double f = operands->first(x);
            const double g = operands->second(x);
            const double df = operands->first.GetDeriv(x);
            const double dg = operands->second.GetDeriv(x);
            return (df * g - f * dg) / (g * g);
        },
        FormatExpression(lhs, rhs, '/'));
}
