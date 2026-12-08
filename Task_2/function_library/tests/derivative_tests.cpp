#include "operators.hpp"
#include "registration.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <utility>

namespace {

constexpr double kDerivativeStep = 1e-5;
constexpr double kNumericalTolerance = 1e-7;
constexpr double kAnalyticalTolerance = 1e-12;

// Вычисляет производную через центральную конечную разность
double NumericalDerivative(const TFunction& function,
                           double x,
                           double step = kDerivativeStep) {
    return (function(x + step) - function(x - step)) /
           (2.0 * step);
}

// Сравнивает производную с аналитическими контрольными значениями
void ExpectAnalyticalDerivative(
    const TFunction& function,
    std::initializer_list<std::pair<double, double>> cases) {

    for (const auto& [x, expected] : cases) {
        SCOPED_TRACE(
            testing::Message()
                << "Function: " << function.ToString()
                << ", x = " << x);

        const double actual = function.GetDeriv(x);

        EXPECT_TRUE(std::isfinite(actual));

        if (!std::isfinite(actual)) {
            continue;
        }

        const double tolerance =
            kAnalyticalTolerance *
            std::max(1.0, std::abs(expected));

        EXPECT_NEAR(actual, expected, tolerance);
    }
}

// Сравнивает аналитическую производную с численной
void ExpectDerivativeMatchesNumerical(
    const TFunction& function,
    std::initializer_list<double> points) {

    for (double x : points) {
        SCOPED_TRACE(
            testing::Message()
                << "Function: " << function.ToString()
                << ", x = " << x);

        const double analytical = function.GetDeriv(x);
        const double numerical = NumericalDerivative(function, x);

        EXPECT_TRUE(std::isfinite(analytical));
        EXPECT_TRUE(std::isfinite(numerical));

        // Неконечные результаты не сравниваем через EXPECT_NEAR
        if (!std::isfinite(analytical) || !std::isfinite(numerical)) {
            continue;
        }

        const double tolerance =
            kNumericalTolerance *
            std::max(1.0, std::abs(numerical));

        EXPECT_NEAR(analytical, numerical, tolerance);
    }
}

// Создаёт выражение со всеми пятью основными функциями
TFunction MakeAllBasicFunctionsExpression(
    const FunctionFactory& factory) {

    const auto x = factory.Create("ident");
    const auto one = factory.Create("const", 1.0);
    const auto square = factory.Create("power", 2.0);
    const auto exponential = factory.Create("exp");
    const auto polynomial =
        factory.Create("polynomial", {1, 2, 1});

    // h(x) = exp(x) * (1 + x + x^2) / (x^2 + 1)
    return (*exponential * (*polynomial - *x)) /
           (*square + *one);
}

} // namespace

// Проверяет производную выражения со всеми основными функциями
TEST(DerivativeTest, ExpressionWithAllBasicFunctions) {
    const auto factory = CreateDefaultFactory();
    const TFunction h =
        MakeAllBasicFunctionsExpression(factory);

    ExpectAnalyticalDerivative(h, {
        {-1.0, 0.5 * std::exp(-1.0)},
        { 0.0, 2.0},
        { 1.0, 1.5 * std::exp(1.0)},
        { 2.0, 1.28 * std::exp(2.0)}
    });
}

// Проверяет производную глубоко вложенного произведения
TEST(DerivativeTest, DeeplyNestedProduct) {
    const auto factory = CreateDefaultFactory();

    const auto x = factory.Create("ident");
    const auto one = factory.Create("const", 1.0);
    const auto two = factory.Create("const", 2.0);

    // h(x) = (x + 1)(x - 1)(x + 2)(x - 2)
    const TFunction h =
        (*x + *one) * (*x - *one) *
        (*x + *two) * (*x - *two);

    // h'(x) = 4x^3 - 10x
    ExpectAnalyticalDerivative(h, {
        {-2.0, -12.0},
        {-1.0,   6.0},
        { 0.0,   0.0},
        { 1.0,  -6.0},
        { 2.0,  12.0},
        { 3.0,  78.0}
    });
}

// Проверяет производную при нулевом значении функции и производной
TEST(DerivativeTest, ProductDerivativeAtSpecialPoints) {
    const auto factory = CreateDefaultFactory();

    const auto x = factory.Create("ident");
    const auto exponential = factory.Create("exp");

    // h(x) = x * exp(x), h'(x) = (x + 1) * exp(x)
    const TFunction h = *x * *exponential;

    ExpectAnalyticalDerivative(h, {
        {-1.0, 0.0},
        { 0.0, 1.0},
        { 1.0, 2.0 * std::exp(1.0)}
    });

    EXPECT_DOUBLE_EQ(h(0.0), 0.0);
    EXPECT_DOUBLE_EQ(h.GetDeriv(0.0), 1.0);

    EXPECT_NE(h(-1.0), 0.0);
    EXPECT_DOUBLE_EQ(h.GetDeriv(-1.0), 0.0);
}

// Проверяет степени 0 и 1 внутри составного выражения
TEST(DerivativeTest, SpecialPowersInExpression) {
    const auto factory = CreateDefaultFactory();

    const auto powerZero = factory.Create("power", 0);
    const auto powerOne = factory.Create("power", 1);
    const auto exponential = factory.Create("exp");

    // h(x) = (1 + x) * exp(x), h'(x) = (x + 2) * exp(x)
    const TFunction h =
        (*powerZero + *powerOne) * *exponential;

    ExpectAnalyticalDerivative(h, {
        {-2.0, 0.0},
        {-1.0, std::exp(-1.0)},
        { 0.0, 2.0},
        { 1.0, 3.0 * std::exp(1.0)}
    });
}

// Проверяет отрицательную степень внутри произведения
TEST(DerivativeTest, NegativePowerInProduct) {
    const auto factory = CreateDefaultFactory();

    const auto inverseSquare = factory.Create("power", -2);
    const auto x = factory.Create("ident");

    // h(x) = x^(-2) * x, h'(x) = -1 / x^2
    const TFunction h = *inverseSquare * *x;

    ExpectAnalyticalDerivative(h, {
        {-2.0, -0.25},
        {-1.0, -1.0},
        { 0.5, -4.0},
        { 1.0, -1.0},
        { 2.0, -0.25}
    });
}

// Проверяет дробную степень и границу области определения
TEST(DerivativeTest, FractionalPowerInProduct) {
    const auto factory = CreateDefaultFactory();

    const auto squareRoot = factory.Create("power", 0.5);
    const auto x = factory.Create("ident");
    const auto one = factory.Create("const", 1.0);

    // h(x) = sqrt(x) * (x + 1)
    const TFunction h = *squareRoot * (*x + *one);

    ExpectAnalyticalDerivative(h, {
        {0.25, 1.75},
        {1.0, 2.0},
        {4.0, 3.25}
    });

    // В нуле производная бесконечна, при x < 0 не определена
    const double atZero = h.GetDeriv(0.0);
    EXPECT_TRUE(std::isinf(atZero));
    EXPECT_GT(atZero, 0.0);

    EXPECT_TRUE(std::isnan(h.GetDeriv(-1.0)));
}

// Проверяет производную сокращаемого выражения с разрывом
TEST(DerivativeTest, RemovableDiscontinuityDerivative) {
    const auto factory = CreateDefaultFactory();

    const auto square = factory.Create("power", 2);
    const auto x = factory.Create("ident");
    const auto one = factory.Create("const", 1.0);

    // h(x) = (x^2 - 1) / (x - 1)
    const TFunction h =
        (*square - *one) / (*x - *one);

    ExpectAnalyticalDerivative(h, {
        {-2.0, 1.0},
        { 0.0, 1.0},
        { 2.0, 1.0},
        { 3.0, 1.0}
    });

    // В точке x = 1 исходное выражение не определено
    EXPECT_TRUE(std::isnan(h(1.0)));
    EXPECT_TRUE(std::isnan(h.GetDeriv(1.0)));
}

// Сравнивает производные основных функций с конечными разностями
TEST(DerivativeTest, BasicFunctionsMatchNumericalDerivative) {
    const auto factory = CreateDefaultFactory();

    const auto ident = factory.Create("ident");
    ExpectDerivativeMatchesNumerical(
        *ident, {-2.0, 0.0, 2.0});

    const auto constant = factory.Create("const", 3.5);
    ExpectDerivativeMatchesNumerical(
        *constant, {-2.0, 0.0, 2.0});

    const auto cube = factory.Create("power", 3);
    ExpectDerivativeMatchesNumerical(
        *cube, {-2.0, -1.0, 0.0, 1.0, 2.0});

    const auto inverseSquare = factory.Create("power", -2);
    ExpectDerivativeMatchesNumerical(
        *inverseSquare, {-2.0, -1.0, 1.0, 2.0});

    const auto squareRoot = factory.Create("power", 0.5);
    ExpectDerivativeMatchesNumerical(
        *squareRoot, {0.5, 1.0, 2.0, 4.0});

    const auto exponential = factory.Create("exp");
    ExpectDerivativeMatchesNumerical(
        *exponential, {-2.0, -1.0, 0.0, 1.0, 2.0});

    const auto polynomial =
        factory.Create("polynomial", {7, 0, 3, 15});
    ExpectDerivativeMatchesNumerical(
        *polynomial, {-2.0, -1.0, 0.0, 1.0, 2.0});
}

// Сравнивает производные составных выражений с конечными разностями
TEST(DerivativeTest, ExpressionsMatchNumericalDerivative) {
    const auto factory = CreateDefaultFactory();

    const auto x = factory.Create("ident");
    const auto one = factory.Create("const", 1.0);
    const auto three = factory.Create("const", 3.0);
    const auto square = factory.Create("power", 2);
    const auto exponential = factory.Create("exp");

    // h1(x) = (x^2 + 3) * exp(x)
    const TFunction h1 =
        (*square + *three) * *exponential;

    ExpectDerivativeMatchesNumerical(
        h1, {-2.0, -1.0, 0.0, 1.0, 2.0});

    // h2(x) = (x^2 + 1) / (x + 1)
    const TFunction h2 =
        (*square + *one) / (*x + *one);

    ExpectDerivativeMatchesNumerical(
        h2, {-2.0, 0.0, 1.0, 2.0});

    // h3 содержит все пять основных функций
    const TFunction h3 =
        MakeAllBasicFunctionsExpression(factory);

    ExpectDerivativeMatchesNumerical(
        h3, {-2.0, -1.0, 0.0, 1.0, 2.0});
}

// Проверяет повторные вычисления значения и производной
TEST(DerivativeTest, RepeatedDerivativeEvaluation) {
    const auto factory = CreateDefaultFactory();

    const auto square = factory.Create("power", 2);
    const auto x = factory.Create("ident");
    const auto one = factory.Create("const", 1.0);

    // h(x) = (x^2 + 1) * x
    const TFunction h = (*square + *one) * *x;

    EXPECT_DOUBLE_EQ(h.GetDeriv(2.0), 13.0);
    EXPECT_DOUBLE_EQ(h(2.0), 10.0);

    EXPECT_DOUBLE_EQ(h.GetDeriv(0.0), 1.0);
    EXPECT_DOUBLE_EQ(h.GetDeriv(-3.0), 28.0);
    EXPECT_DOUBLE_EQ(h(-3.0), -30.0);

    EXPECT_DOUBLE_EQ(h.GetDeriv(1.0), 4.0);
    EXPECT_DOUBLE_EQ(h.GetDeriv(2.0), 13.0);
}
