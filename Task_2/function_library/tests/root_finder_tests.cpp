#include "root_finder.hpp"

#include "operators.hpp"
#include "registration.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cmath>
#include <initializer_list>
#include <limits>
#include <stdexcept>

namespace {

constexpr double kRootTolerance = 1e-6;

// Создаёт тождественную функцию f(x) = x
TFunction MakeIdentity() {
    return TFunction(
        [](double x) { return x; },
        [](double) { return 1.0; },
        "x");
}

// Создаёт линейную функцию f(x) = ax + b
TFunction MakeLinear(double a, double b) {
    return TFunction(
        [a, b](double x) { return a * x + b; },
        [a](double) { return a; },
        "linear");
}

// Проверяет близость найденного корня и невязку функции
void ExpectRootNear(const TFunction& function,
                    double x0,
                    double step,
                    int iterations,
                    double expectedRoot) {
    SCOPED_TRACE(testing::Message()
                 << "Function: " << function.ToString()
                 << ", x0 = " << x0
                 << ", step = " << step
                 << ", iterations = " << iterations
                 << ", expected root = " << expectedRoot);

    const double root = FindRoot(function, x0, step, iterations);
    ASSERT_TRUE(std::isfinite(root));
    EXPECT_NEAR(root, expectedRoot, kRootTolerance);

    const double residual = function(root);
    ASSERT_TRUE(std::isfinite(residual));
    EXPECT_NEAR(residual, 0.0, kRootTolerance);
}

} // namespace

// Проверяет возврат начального приближения без итераций
TEST(RootFinderTest, ZeroIterationsReturnsInitialGuess) {
    const TFunction f = MakeLinear(1.0, -2.0);

    EXPECT_DOUBLE_EQ(FindRoot(f, 6.0, 0.25, 0), 6.0);
    EXPECT_DOUBLE_EQ(FindRoot(f, -3.0, 0.25, 0), -3.0);
}

// Проверяет формулу одного шага градиентного спуска
TEST(RootFinderTest, SingleIteration) {
    const TFunction f = MakeLinear(1.0, -2.0);
    EXPECT_DOUBLE_EQ(FindRoot(f, 6.0, 0.25, 1), 5.0);
}

// Проверяет последовательное обновление приближения
TEST(RootFinderTest, MultipleIterations) {
    const TFunction f = MakeLinear(1.0, -2.0);

    EXPECT_DOUBLE_EQ(FindRoot(f, 6.0, 0.25, 1), 5.0);
    EXPECT_DOUBLE_EQ(FindRoot(f, 6.0, 0.25, 2), 4.25);
    EXPECT_DOUBLE_EQ(FindRoot(f, 6.0, 0.25, 3), 3.6875);
    EXPECT_DOUBLE_EQ(FindRoot(f, 6.0, 0.25, 4), 3.265625);
}

// Проверяет, что обновление учитывает производную функции
TEST(RootFinderTest, UpdateUsesFunctionDerivative) {
    const TFunction f = MakeLinear(2.0, -4.0);

    EXPECT_DOUBLE_EQ(FindRoot(f, 3.0, 0.125, 1), 2.5);
    EXPECT_DOUBLE_EQ(FindRoot(f, 3.0, 0.125, 2), 2.25);
}

// Проверяет поиск нуля тождественной функции через фабрику
TEST(RootFinderTest, FindIdentityRoot) {
    const auto factory = CreateDefaultFactory();
    const auto f = factory.Create("ident");

    ExpectRootNear(*f, 5.0, 0.25, 100, 0.0);
}

// Проверяет поиск корня линейного составного выражения
TEST(RootFinderTest, FindLinearFunctionRoot) {
    const auto factory = CreateDefaultFactory();
    const auto x = factory.Create("ident");
    const auto two = factory.Create("const", 2.0);
    const auto four = factory.Create("const", 4.0);

    const TFunction f = *two * *x - *four;
    ExpectRootNear(f, 0.0, 0.125, 100, 2.0);
}

// Проверяет поиск положительного корня полинома
TEST(RootFinderTest, FindPositivePolynomialRoot) {
    const auto factory = CreateDefaultFactory();
    const auto f = factory.Create("polynomial", {-4, 0, 1});

    ExpectRootNear(*f, 1.5, 0.05, 100, 2.0);
}

// Проверяет поиск отрицательного корня того же полинома
TEST(RootFinderTest, FindNegativePolynomialRoot) {
    const auto factory = CreateDefaultFactory();
    const auto f = factory.Create("polynomial", {-4, 0, 1});

    ExpectRootNear(*f, -1.5, 0.05, 100, -2.0);
}

// Проверяет поиск корня выражения с экспонентой
TEST(RootFinderTest, FindExponentialExpressionRoot) {
    const auto factory = CreateDefaultFactory();
    const auto exponential = factory.Create("exp");
    const auto one = factory.Create("const", 1.0);

    const TFunction f = *exponential - *one;
    ExpectRootNear(f, 0.5, 0.1, 200, 0.0);
}

// Проверяет поиск корня вложенного произведения
TEST(RootFinderTest, FindCompositeExpressionRoot) {
    const auto factory = CreateDefaultFactory();
    const auto x = factory.Create("ident");
    const auto one = factory.Create("const", 1.0);
    const auto two = factory.Create("const", 2.0);

    const TFunction f = (*x - *two) * (*x + *one);
    ExpectRootNear(f, 1.5, 0.05, 100, 2.0);
}

// Проверяет отсутствие остановки в уже найденном корне
TEST(RootFinderTest, InitialGuessIsRoot) {
    const TFunction f = MakeLinear(1.0, -2.0);
    EXPECT_DOUBLE_EQ(FindRoot(f, 2.0, 0.25, 10), 2.0);
}

// Проверяет стационарную точку, не являющуюся корнем
TEST(RootFinderTest, ZeroDerivativeOutsideRoot) {
    const auto factory = CreateDefaultFactory();
    const auto f = factory.Create("polynomial", {-4, 0, 1});

    const double root = FindRoot(*f, 0.0, 0.05, 100);
    EXPECT_DOUBLE_EQ(root, 0.0);
    EXPECT_DOUBLE_EQ((*f)(root), -4.0);
}

// Проверяет нулевую постоянную функцию
TEST(RootFinderTest, ZeroConstantFunction) {
    const TFunction f = MakeLinear(0.0, 0.0);
    EXPECT_DOUBLE_EQ(FindRoot(f, 3.5, 0.1, 100), 3.5);
}

// Проверяет ненулевую функцию без корней и с нулевой производной
TEST(RootFinderTest, NonZeroConstantFunction) {
    const TFunction f = MakeLinear(0.0, 5.0);

    const double root = FindRoot(f, 3.5, 0.1, 100);
    EXPECT_DOUBLE_EQ(root, 3.5);
    EXPECT_DOUBLE_EQ(f(root), 5.0);
}

// Проверяет минимум функции потерь при отсутствии корней
TEST(RootFinderTest, FunctionWithoutRealRoots) {
    const auto factory = CreateDefaultFactory();
    const auto f = factory.Create("polynomial", {1, 0, 1});

    const double root = FindRoot(*f, 0.5, 0.1, 100);
    EXPECT_NEAR(root, 0.0, kRootTolerance);
    EXPECT_NEAR((*f)(root), 1.0, kRootTolerance);
}

// Проверяет расходимость при слишком большом шаге
TEST(RootFinderTest, LargeStepDoesNotTriggerConvergenceCheck) {
    const TFunction f = MakeIdentity();
    EXPECT_DOUBLE_EQ(FindRoot(f, 1.0, 3.0, 5), -32.0);
}

// Проверяет продолжение итераций после появления NaN
TEST(RootFinderTest, NonFiniteFunctionValue) {
    int valueCalls = 0;
    int derivativeCalls = 0;
    const double nan = std::numeric_limits<double>::quiet_NaN();

    const TFunction f(
        [&](double) { ++valueCalls; return nan; },
        [&](double) { ++derivativeCalls; return 1.0; },
        "nan_function");

    const double root = FindRoot(f, 1.0, 0.1, 3);
    EXPECT_TRUE(std::isnan(root));
    EXPECT_EQ(valueCalls, 3);
    EXPECT_EQ(derivativeCalls, 3);
}

// Проверяет продолжение итераций при бесконечной производной
TEST(RootFinderTest, NonFiniteDerivative) {
    int valueCalls = 0;
    int derivativeCalls = 0;
    const double inf = std::numeric_limits<double>::infinity();

    const TFunction f(
        [&](double) { ++valueCalls; return 1.0; },
        [&](double) { ++derivativeCalls; return inf; },
        "infinite_derivative");

    const double root = FindRoot(f, 1.0, 0.1, 3);
    EXPECT_TRUE(std::isinf(root));
    EXPECT_LT(root, 0.0);
    EXPECT_EQ(valueCalls, 3);
    EXPECT_EQ(derivativeCalls, 3);
}

// Проверяет переполнение при обновлении приближения
TEST(RootFinderTest, ArithmeticOverflow) {
    const TFunction f = MakeIdentity();
    const double root = FindRoot(f, 1e308, 4.0, 1);

    EXPECT_TRUE(std::isinf(root));
    EXPECT_LT(root, 0.0);
}

// Проверяет запрет отрицательного числа итераций
TEST(RootFinderTest, RejectsNegativeIterations) {
    const TFunction f = MakeIdentity();
    EXPECT_THROW(FindRoot(f, 1.0, 0.1, -1), std::invalid_argument);
    EXPECT_THROW(FindRoot(f, 1.0, 0.1, -100), std::invalid_argument);
}

// Проверяет запрет положительного и отрицательного нуля для шага
TEST(RootFinderTest, RejectsZeroStep) {
    const TFunction f = MakeIdentity();
    EXPECT_THROW(FindRoot(f, 1.0, 0.0, 10), std::invalid_argument);
    EXPECT_THROW(FindRoot(f, 1.0, -0.0, 10), std::invalid_argument);
}

// Проверяет запрет отрицательного шага
TEST(RootFinderTest, RejectsNegativeStep) {
    const TFunction f = MakeIdentity();
    EXPECT_THROW(FindRoot(f, 1.0, -0.1, 10), std::invalid_argument);
}

// Проверяет запрет NaN и бесконечностей в размере шага
TEST(RootFinderTest, RejectsNonFiniteStep) {
    const TFunction f = MakeIdentity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    for (double step : {nan, inf, -inf}) {
        SCOPED_TRACE(testing::Message() << "step = " << step);
        EXPECT_THROW(FindRoot(f, 1.0, step, 10), std::invalid_argument);
    }
}

// Проверяет запрет NaN и бесконечностей в начальной точке
TEST(RootFinderTest, RejectsNonFiniteInitialGuess) {
    const TFunction f = MakeIdentity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    for (double x0 : {nan, inf, -inf}) {
        SCOPED_TRACE(testing::Message() << "x0 = " << x0);
        EXPECT_THROW(FindRoot(f, x0, 0.1, 10), std::invalid_argument);
    }
}

// Проверяет валидацию даже при нулевом числе итераций
TEST(RootFinderTest, ValidatesParametersWithZeroIterations) {
    const TFunction f = MakeIdentity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    EXPECT_THROW(FindRoot(f, nan, 0.1, 0), std::invalid_argument);
    EXPECT_THROW(FindRoot(f, inf, 0.1, 0), std::invalid_argument);
    EXPECT_THROW(FindRoot(f, 1.0, 0.0, 0), std::invalid_argument);
    EXPECT_THROW(FindRoot(f, 1.0, -0.1, 0), std::invalid_argument);
    EXPECT_THROW(FindRoot(f, 1.0, nan, 0), std::invalid_argument);
    EXPECT_THROW(FindRoot(f, 1.0, inf, 0), std::invalid_argument);
}

// Проверяет отсутствие вызовов функции при некорректных параметрах
TEST(RootFinderTest, InvalidParametersDoNotInvokeFunction) {
    testing::MockFunction<double(double)> valueMock;
    testing::MockFunction<double(double)> derivativeMock;
    const TFunction f(
        valueMock.AsStdFunction(), derivativeMock.AsStdFunction(), "test");

    EXPECT_CALL(valueMock, Call(testing::_)).Times(0);
    EXPECT_CALL(derivativeMock, Call(testing::_)).Times(0);

    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(FindRoot(f, 1.0, -0.1, 10), std::invalid_argument);
    EXPECT_THROW(FindRoot(f, 1.0, 0.1, -1), std::invalid_argument);
    EXPECT_THROW(FindRoot(f, nan, 0.1, 10), std::invalid_argument);
}

// Проверяет один вызов каждого функтора на каждой итерации
TEST(RootFinderTest, EvaluatesEachFunctorOncePerIteration) {
    testing::MockFunction<double(double)> valueMock;
    testing::MockFunction<double(double)> derivativeMock;
    const TFunction f(
        valueMock.AsStdFunction(), derivativeMock.AsStdFunction(), "test");

    EXPECT_CALL(valueMock, Call(testing::_))
        .Times(5)
        .WillRepeatedly(testing::Return(1.0));
    EXPECT_CALL(derivativeMock, Call(testing::_))
        .Times(5)
        .WillRepeatedly(testing::Return(2.0));

    EXPECT_DOUBLE_EQ(FindRoot(f, 10.0, 0.5, 5), 5.0);
}

// Проверяет аргументы и порядок вызовов функторов
TEST(RootFinderTest, EvaluatorsReceiveCurrentApproximation) {
    testing::MockFunction<double(double)> valueMock;
    testing::MockFunction<double(double)> derivativeMock;
    const TFunction f(
        valueMock.AsStdFunction(), derivativeMock.AsStdFunction(), "test");

    testing::InSequence sequence;
    EXPECT_CALL(valueMock, Call(3.0)).WillOnce(testing::Return(2.0));
    EXPECT_CALL(derivativeMock, Call(3.0)).WillOnce(testing::Return(2.0));
    EXPECT_CALL(valueMock, Call(2.5)).WillOnce(testing::Return(1.0));
    EXPECT_CALL(derivativeMock, Call(2.5)).WillOnce(testing::Return(2.0));

    EXPECT_DOUBLE_EQ(FindRoot(f, 3.0, 0.125, 2), 2.25);
}

// Проверяет отсутствие досрочной остановки при точном корне
TEST(RootFinderTest, DoesNotStopAtExactRoot) {
    testing::MockFunction<double(double)> valueMock;
    testing::MockFunction<double(double)> derivativeMock;
    const TFunction f(
        valueMock.AsStdFunction(), derivativeMock.AsStdFunction(), "test");

    EXPECT_CALL(valueMock, Call(2.0))
        .Times(5)
        .WillRepeatedly(testing::Return(0.0));
    EXPECT_CALL(derivativeMock, Call(2.0))
        .Times(5)
        .WillRepeatedly(testing::Return(1.0));

    EXPECT_DOUBLE_EQ(FindRoot(f, 2.0, 0.1, 5), 2.0);
}

// Проверяет отсутствие досрочной остановки при нулевой производной
TEST(RootFinderTest, DoesNotStopAtZeroDerivative) {
    testing::MockFunction<double(double)> valueMock;
    testing::MockFunction<double(double)> derivativeMock;
    const TFunction f(
        valueMock.AsStdFunction(), derivativeMock.AsStdFunction(), "test");

    EXPECT_CALL(valueMock, Call(3.0))
        .Times(5)
        .WillRepeatedly(testing::Return(5.0));
    EXPECT_CALL(derivativeMock, Call(3.0))
        .Times(5)
        .WillRepeatedly(testing::Return(0.0));

    EXPECT_DOUBLE_EQ(FindRoot(f, 3.0, 0.1, 5), 3.0);
}

// Проверяет отсутствие вызовов функторов при нуле итераций
TEST(RootFinderTest, ZeroIterationsDoNotInvokeEvaluators) {
    testing::MockFunction<double(double)> valueMock;
    testing::MockFunction<double(double)> derivativeMock;
    const TFunction f(
        valueMock.AsStdFunction(), derivativeMock.AsStdFunction(), "test");

    EXPECT_CALL(valueMock, Call(testing::_)).Times(0);
    EXPECT_CALL(derivativeMock, Call(testing::_)).Times(0);

    EXPECT_DOUBLE_EQ(FindRoot(f, 2.0, 0.1, 0), 2.0);
}

// Проверяет передачу исключения функтора значения
TEST(RootFinderTest, ValueExceptionPropagation) {
    testing::MockFunction<double(double)> valueMock;
    testing::MockFunction<double(double)> derivativeMock;
    const TFunction f(
        valueMock.AsStdFunction(), derivativeMock.AsStdFunction(), "test");

    EXPECT_CALL(valueMock, Call(1.0))
        .WillOnce(testing::Throw(std::runtime_error("Value failed")));
    EXPECT_CALL(derivativeMock, Call(testing::_)).Times(0);

    EXPECT_THROW(FindRoot(f, 1.0, 0.1, 5), std::runtime_error);
}

// Проверяет передачу исключения функтора производной
TEST(RootFinderTest, DerivativeExceptionPropagation) {
    testing::MockFunction<double(double)> valueMock;
    testing::MockFunction<double(double)> derivativeMock;
    const TFunction f(
        valueMock.AsStdFunction(), derivativeMock.AsStdFunction(), "test");

    EXPECT_CALL(valueMock, Call(1.0)).WillOnce(testing::Return(1.0));
    EXPECT_CALL(derivativeMock, Call(1.0))
        .WillOnce(testing::Throw(std::domain_error("Derivative failed")));

    EXPECT_THROW(FindRoot(f, 1.0, 0.1, 5), std::domain_error);
}
