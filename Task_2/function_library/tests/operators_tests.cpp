#include "operators.hpp"
#include "registration.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

// Создаёт тестовую функцию f(x) = x^2
TFunction MakeSquare() {
    return TFunction(
        [](double x) { return x * x; },
        [](double x) { return 2.0 * x; }, "x^2");
}

// Создаёт тестовую функцию g(x) = 2x + 3
TFunction MakeLinear() {
    return TFunction(
        [](double x) { return 2.0 * x + 3.0; },
        [](double) { return 2.0; }, "2*x + 3");
}

// Создаёт функцию-константу
TFunction MakeConstant(double value, std::string name) {
    return TFunction(
        [value](double) { return value; },
        [](double) { return 0.0; }, std::move(name));
}

// Создаёт тождественную функцию
TFunction MakeIdent() {
    return TFunction(
        [](double x) { return x; },
        [](double) { return 1.0; }, "x");
}

} // namespace

// Проверяет значение суммы
TEST(OperatorsTest, AdditionValue) {
    const TFunction h = MakeSquare() + MakeLinear();
    EXPECT_DOUBLE_EQ(h(-1.0), 2.0);
    EXPECT_DOUBLE_EQ(h(0.0), 3.0);
    EXPECT_DOUBLE_EQ(h(2.0), 11.0);
}

// Проверяет производную суммы
TEST(OperatorsTest, AdditionDerivative) {
    const TFunction h = MakeSquare() + MakeLinear();
    EXPECT_DOUBLE_EQ(h.GetDeriv(-1.0), 0.0);
    EXPECT_DOUBLE_EQ(h.GetDeriv(2.0), 6.0);
}

// Проверяет значение разности
TEST(OperatorsTest, SubtractionValue) {
    const TFunction h = MakeSquare() - MakeLinear();
    EXPECT_DOUBLE_EQ(h(2.0), -3.0);
}

// Проверяет производную разности
TEST(OperatorsTest, SubtractionDerivative) {
    const TFunction h = MakeSquare() - MakeLinear();
    EXPECT_DOUBLE_EQ(h.GetDeriv(2.0), 2.0);
}

// Проверяет порядок операндов при вычитании
TEST(OperatorsTest, SubtractionOperandOrder) {
    const TFunction h = MakeLinear() - MakeSquare();
    EXPECT_DOUBLE_EQ(h(2.0), 3.0);
    EXPECT_DOUBLE_EQ(h.GetDeriv(2.0), -2.0);
}

// Проверяет значение произведения
TEST(OperatorsTest, MultiplicationValue) {
    const TFunction h = MakeSquare() * MakeLinear();
    EXPECT_DOUBLE_EQ(h(2.0), 28.0);
}

// Проверяет правило производной произведения
TEST(OperatorsTest, MultiplicationDerivative) {
    const TFunction h = MakeSquare() * MakeLinear();
    EXPECT_DOUBLE_EQ(h.GetDeriv(2.0), 36.0);
}

// Проверяет значение частного
TEST(OperatorsTest, DivisionValue) {
    const TFunction h = MakeSquare() / MakeLinear();
    EXPECT_DOUBLE_EQ(h(2.0), 4.0 / 7.0);
}

// Проверяет правило производной частного
TEST(OperatorsTest, DivisionDerivative) {
    const TFunction h = MakeSquare() / MakeLinear();
    EXPECT_DOUBLE_EQ(h.GetDeriv(2.0), 20.0 / 49.0);
}

// Проверяет порядок операндов при делении
TEST(OperatorsTest, DivisionOperandOrder) {
    const TFunction h = MakeLinear() / MakeSquare();
    EXPECT_DOUBLE_EQ(h(2.0), 7.0 / 4.0);
    EXPECT_DOUBLE_EQ(h.GetDeriv(2.0), -5.0 / 4.0);
}

// Проверяет вложенные сложения
TEST(OperatorsTest, NestedAddition) {
    const TFunction x = MakeIdent();
    const TFunction h = (x + x) + (x + x);
    EXPECT_DOUBLE_EQ(h(3.0), 12.0);
    EXPECT_DOUBLE_EQ(h.GetDeriv(3.0), 4.0);
}

// Проверяет умножение составных выражений
TEST(OperatorsTest, ProductOfExpressions) {
    const TFunction x = MakeIdent();
    const TFunction one = MakeConstant(1.0, "1");
    const TFunction h = (x + one) * (x - one);
    EXPECT_DOUBLE_EQ(h(2.0), 3.0);
    EXPECT_DOUBLE_EQ(h.GetDeriv(2.0), 4.0);
}

// Проверяет деление составных выражений
TEST(OperatorsTest, DivisionOfExpressions) {
    const TFunction x = MakeIdent();
    const TFunction one = MakeConstant(1.0, "1");
    const TFunction h = (MakeSquare() + one) / (x + one);
    EXPECT_DOUBLE_EQ(h(2.0), 5.0 / 3.0);
    EXPECT_DOUBLE_EQ(h.GetDeriv(2.0), 7.0 / 9.0);
}

// Проверяет выражение со всеми четырьмя операторами
TEST(OperatorsTest, MixedArithmeticExpression) {
    const TFunction x = MakeIdent();
    const TFunction one = MakeConstant(1.0, "1");
    const TFunction two = MakeConstant(2.0, "2");
    const TFunction three = MakeConstant(3.0, "3");
    const TFunction h = ((MakeSquare() + three) * (x - one)) / (x + two);
    EXPECT_DOUBLE_EQ(h(2.0), 1.75);
    EXPECT_DOUBLE_EQ(h.GetDeriv(2.0), 2.3125);
}

// Проверяет производную глубоко вложенного выражения
TEST(OperatorsTest, NestedExpressionDerivative) {
    const TFunction h = (MakeSquare() + MakeConstant(3.0, "3")) *
                        TFunction([](double v) { return std::exp(v); },
                                  [](double v) { return std::exp(v); }, "exp(x)");
    EXPECT_NEAR(h(2.0), 7.0 * std::exp(2.0), 1e-12);
    EXPECT_NEAR(h.GetDeriv(2.0), 11.0 * std::exp(2.0), 1e-12);
}

// Проверяет повторное использование одного операнда
TEST(OperatorsTest, SameOperandUsedMultipleTimes) {
    const TFunction x = MakeIdent();
    const TFunction h = (x + x) * (x + x);
    EXPECT_DOUBLE_EQ(h(3.0), 36.0);
    EXPECT_DOUBLE_EQ(h.GetDeriv(3.0), 24.0);
}

// Проверяет присваивание выражения его же операнду
TEST(OperatorsTest, AssignmentWithOwnOperand) {
    TFunction f = MakeSquare();
    const TFunction g = MakeLinear();
    f = f + g;
    EXPECT_DOUBLE_EQ(f(2.0), 11.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(2.0), 6.0);
}

// Проверяет пример из задания с фабрикой и полиномом
TEST(OperatorsTest, AssignmentExample) {
    const auto factory = CreateDefaultFactory();
    const auto f = factory.Create("power", 2);
    const auto g = factory.Create("polynomial", {7, 0, 3, 15});
    const TFunction h = *f + *g;
    EXPECT_DOUBLE_EQ(h(1.0), 26.0);
    EXPECT_DOUBLE_EQ(h.GetDeriv(1.0), 53.0);
}

// Проверяет строку суммы
TEST(OperatorsTest, AdditionToString) {
    EXPECT_EQ((MakeSquare() + MakeConstant(3.0, "3")).ToString(),
              "((x^2) + (3))");
}

// Проверяет строку разности
TEST(OperatorsTest, SubtractionToString) {
    EXPECT_EQ((MakeSquare() - MakeConstant(3.0, "3")).ToString(),
              "((x^2) - (3))");
}

// Проверяет строку произведения
TEST(OperatorsTest, MultiplicationToString) {
    EXPECT_EQ((MakeSquare() * MakeConstant(3.0, "3")).ToString(),
              "((x^2) * (3))");
}

// Проверяет строку частного
TEST(OperatorsTest, DivisionToString) {
    EXPECT_EQ((MakeSquare() / MakeConstant(3.0, "3")).ToString(),
              "((x^2) / (3))");
}

// Проверяет скобки у вложенных выражений
TEST(OperatorsTest, NestedExpressionToString) {
    const TFunction h = (MakeSquare() + MakeConstant(3.0, "3")) * MakeIdent();
    EXPECT_EQ(h.ToString(), "((((x^2) + (3))) * (x))");
}

// Проверяет скобки у полинома
TEST(OperatorsTest, PolynomialOperandToString) {
    const auto factory = CreateDefaultFactory();
    const auto p = factory.Create("polynomial", {1, 2});
    const TFunction h = *p * MakeSquare();
    EXPECT_EQ(h.ToString(), "((1 + 2*x) * (x^2))");
}

// Проверяет отрицательные операнды в строке
TEST(OperatorsTest, NegativeOperandToString) {
    const TFunction h = MakeIdent() - MakeConstant(-2.0, "-2");
    EXPECT_EQ(h.ToString(), "((x) - (-2))");
}

// Проверяет обозначение функции без имени
TEST(OperatorsTest, EmptyOperandRepresentation) {
    const TFunction unnamed(
        [](double x) { return x; }, [](double) { return 1.0; }, "");
    EXPECT_EQ((unnamed + MakeIdent()).ToString(),
              "((<unnamed>) + (x))");
}

// Проверяет неизменность строк исходных функций
TEST(OperatorsTest, OriginalRepresentationUnchanged) {
    const TFunction f = MakeSquare();
    const TFunction g = MakeLinear();
    const TFunction h = f + g;
    EXPECT_EQ(f.ToString(), "x^2");
    EXPECT_EQ(g.ToString(), "2*x + 3");
    EXPECT_EQ(h.ToString(), "((x^2) + (2*x + 3))");
}

// Проверяет работу выражения после уничтожения исходных функций
TEST(OperatorsTest, ExpressionSurvivesOperandsDestruction) {
    auto expression = std::make_unique<TFunction>(MakeSquare() + MakeLinear());
    {
        TFunction f = MakeSquare();
        TFunction g = MakeLinear();
        *expression = f + g;
    }
    EXPECT_DOUBLE_EQ((*expression)(2.0), 11.0);
    EXPECT_DOUBLE_EQ(expression->GetDeriv(2.0), 6.0);
    EXPECT_EQ(expression->ToString(), "((x^2) + (2*x + 3))");
}

// Проверяет выражение после сброса указателей фабрики
TEST(OperatorsTest, ExpressionSurvivesFactoryPointersReset) {
    const auto factory = CreateDefaultFactory();
    auto f = factory.Create("power", 2);
    auto g = factory.Create("const", 3);
    const TFunction h = *f + *g;
    f.reset();
    g.reset();
    EXPECT_DOUBLE_EQ(h(2.0), 7.0);
    EXPECT_DOUBLE_EQ(h.GetDeriv(2.0), 4.0);
    EXPECT_EQ(h.ToString(), "((x^2) + (3))");
}

// Проверяет независимость от присваивания исходным функциям
TEST(OperatorsTest, ExpressionIndependentOfOperandsReassignment) {
    TFunction f = MakeSquare();
    TFunction g = MakeLinear();
    const TFunction h = f + g;
    f = MakeConstant(0.0, "0");
    g = MakeConstant(0.0, "0");
    EXPECT_DOUBLE_EQ(h(2.0), 11.0);
    EXPECT_DOUBLE_EQ(h.GetDeriv(2.0), 6.0);
}

// Проверяет временные операнды
TEST(OperatorsTest, ExpressionWithTemporaryOperands) {
    const TFunction h = MakeSquare() - MakeLinear();
    EXPECT_DOUBLE_EQ(h(2.0), -3.0);
}

// Проверяет константные операнды
TEST(OperatorsTest, ExpressionWithConstOperands) {
    const TFunction f = MakeSquare();
    const TFunction g = MakeLinear();
    const TFunction h = f * g;
    EXPECT_DOUBLE_EQ(h(2.0), 28.0);
}

// Проверяет конструктор копирования выражения
TEST(OperatorsTest, CopyExpression) {
    const TFunction original = MakeSquare() * MakeLinear();
    const TFunction copy(original);
    EXPECT_DOUBLE_EQ(copy(2.0), 28.0);
    EXPECT_DOUBLE_EQ(copy.GetDeriv(2.0), 36.0);
}

// Проверяет копирующее присваивание выражения
TEST(OperatorsTest, CopyAssignmentExpression) {
    const TFunction original = MakeSquare() + MakeLinear();
    TFunction copy = MakeIdent();
    copy = original;
    EXPECT_DOUBLE_EQ(copy(2.0), 11.0);
}

// Проверяет конструктор перемещения выражения
TEST(OperatorsTest, MoveExpression) {
    TFunction original = MakeSquare() + MakeLinear();
    const TFunction moved(std::move(original));
    EXPECT_DOUBLE_EQ(moved(2.0), 11.0);
}

// Проверяет перемещающее присваивание выражения
TEST(OperatorsTest, MoveAssignmentExpression) {
    TFunction original = MakeSquare() + MakeLinear();
    TFunction moved = MakeIdent();
    moved = std::move(original);
    EXPECT_DOUBLE_EQ(moved.GetDeriv(2.0), 6.0);
}

// Проверяет копию после уничтожения исходного выражения
TEST(OperatorsTest, CopySurvivesExpressionDestruction) {
    TFunction copy = MakeIdent();
    {
        const TFunction original = MakeSquare() * MakeLinear();
        copy = original;
    }
    EXPECT_DOUBLE_EQ(copy(2.0), 28.0);
    EXPECT_DOUBLE_EQ(copy.GetDeriv(2.0), 36.0);
}

// Проверяет время жизни вложенных выражений
TEST(OperatorsTest, NestedExpressionLifetime) {
    TFunction result = MakeIdent();
    {
        const TFunction intermediate = MakeSquare() + MakeLinear();
        result = intermediate * MakeIdent();
    }
    EXPECT_DOUBLE_EQ(result(2.0), 22.0);
    EXPECT_DOUBLE_EQ(result.GetDeriv(2.0), 23.0);
}

// Проверяет отсутствие вычислений при создании операторов
TEST(OperatorsTest, OperatorsDoNotEvaluateOperandsOnCreation) {
    int valueCalls = 0;
    int derivativeCalls = 0;
    const TFunction f(
        [&](double x) { ++valueCalls; return x; },
        [&](double) { ++derivativeCalls; return 1.0; }, "x");
    const TFunction g = f;
    const TFunction sum = f + g;
    const TFunction difference = f - g;
    const TFunction product = f * g;
    const TFunction quotient = f / g;
    EXPECT_EQ(valueCalls, 0);
    EXPECT_EQ(derivativeCalls, 0);
    (void)sum;
    (void)difference;
    (void)product;
    (void)quotient;
}

// Проверяет, что ToString не вызывает функторы
TEST(OperatorsTest, ToStringDoesNotEvaluateOperands) {
    int calls = 0;
    const TFunction f(
        [&](double x) { ++calls; return x; },
        [&](double) { ++calls; return 1.0; }, "x");
    const TFunction h = f + f;
    EXPECT_EQ(h.ToString(), "((x) + (x))");
    EXPECT_EQ(calls, 0);
}

// Проверяет, что вычисление значения не вызывает производные
TEST(OperatorsTest, ValueDoesNotInvokeDerivatives) {
    int derivativeCalls = 0;
    const TFunction f(
        [](double x) { return x; },
        [&](double) { ++derivativeCalls; return 1.0; }, "x");
    const TFunction h = f * f;
    EXPECT_DOUBLE_EQ(h(3.0), 9.0);
    EXPECT_EQ(derivativeCalls, 0);
}

// Проверяет, что производная суммы не вызывает значения
TEST(OperatorsTest, AdditionDerivativeDoesNotEvaluateValues) {
    int valueCalls = 0;
    const TFunction f(
        [&](double x) { ++valueCalls; return x; },
        [](double) { return 1.0; }, "x");
    const TFunction h = f + f;
    EXPECT_DOUBLE_EQ(h.GetDeriv(2.0), 2.0);
    EXPECT_EQ(valueCalls, 0);
}

// Проверяет, что производная разности не вызывает значения
TEST(OperatorsTest, SubtractionDerivativeDoesNotEvaluateValues) {
    int valueCalls = 0;
    const TFunction f(
        [&](double x) { ++valueCalls; return x; },
        [](double) { return 1.0; }, "x");
    const TFunction h = f - f;
    EXPECT_DOUBLE_EQ(h.GetDeriv(2.0), 0.0);
    EXPECT_EQ(valueCalls, 0);
}

// Проверяет однократное вычисление каждого аргумента произведения
TEST(OperatorsTest, MultiplicationDerivativeEvaluatesEachOperandOnce) {
    int valueCalls = 0;
    int derivativeCalls = 0;
    const TFunction f(
        [&](double x) { ++valueCalls; return x; },
        [&](double) { ++derivativeCalls; return 1.0; }, "x");
    const TFunction h = f * f;
    EXPECT_DOUBLE_EQ(h.GetDeriv(3.0), 6.0);
    EXPECT_EQ(valueCalls, 2);
    EXPECT_EQ(derivativeCalls, 2);
}

// Проверяет однократное вычисление каждого аргумента частного
TEST(OperatorsTest, DivisionDerivativeEvaluatesEachOperandOnce) {
    int valueCalls = 0;
    int derivativeCalls = 0;
    const TFunction f(
        [&](double x) { ++valueCalls; return x; },
        [&](double) { ++derivativeCalls; return 1.0; }, "x");
    const TFunction h = f / f;
    EXPECT_DOUBLE_EQ(h.GetDeriv(3.0), 0.0);
    EXPECT_EQ(valueCalls, 2);
    EXPECT_EQ(derivativeCalls, 2);
}

// Проверяет передачу аргумента всем функторам
TEST(OperatorsTest, EvaluatorsReceiveCorrectArgument) {
    double lastValue = 0.0;
    double lastDerivative = 0.0;
    const TFunction f(
        [&](double x) { lastValue = x; return x; },
        [&](double x) { lastDerivative = x; return 1.0; }, "x");
    const TFunction h = f * f;
    EXPECT_DOUBLE_EQ(h.GetDeriv(7.5), 15.0);
    EXPECT_DOUBLE_EQ(lastValue, 7.5);
    EXPECT_DOUBLE_EQ(lastDerivative, 7.5);
}

// Проверяет бесконечность при делении на ноль
TEST(OperatorsTest, DivisionByZero) {
    const TFunction h = MakeConstant(1.0, "1") / MakeConstant(0.0, "0");
    EXPECT_TRUE(std::isinf(h(2.0)));
    EXPECT_GT(h(2.0), 0.0);
}

// Проверяет знак бесконечности при отрицательном числителе
TEST(OperatorsTest, NegativeDivisionByZero) {
    const TFunction h = MakeConstant(-1.0, "-1") / MakeConstant(0.0, "0");
    EXPECT_TRUE(std::isinf(h(2.0)));
    EXPECT_LT(h(2.0), 0.0);
}

// Проверяет результат 0/0
TEST(OperatorsTest, ZeroDividedByZero) {
    const TFunction h = MakeConstant(0.0, "0") / MakeConstant(0.0, "0");
    EXPECT_TRUE(std::isnan(h(2.0)));
}

// Проверяет производную 1/x при x=0
TEST(OperatorsTest, ReciprocalDerivativeAtZero) {
    const TFunction h = MakeConstant(1.0, "1") / MakeIdent();
    EXPECT_TRUE(std::isinf(h.GetDeriv(0.0)));
    EXPECT_LT(h.GetDeriv(0.0), 0.0);
}

// Проверяет отсутствие упрощения x/x в нуле
TEST(OperatorsTest, SelfDivisionAtZero) {
    const TFunction x = MakeIdent();
    const TFunction h = x / x;
    EXPECT_TRUE(std::isnan(h(0.0)));
    EXPECT_TRUE(std::isnan(h.GetDeriv(0.0)));
    EXPECT_DOUBLE_EQ(h(2.0), 1.0);
}

// Проверяет распространение бесконечности в значениях
TEST(OperatorsTest, NonFiniteOperandValue) {
    const double inf = std::numeric_limits<double>::infinity();
    const TFunction f(
        [inf](double) { return inf; },
        [](double) { return 0.0; }, "inf");
    EXPECT_TRUE(std::isinf((f + MakeIdent())(2.0)));
}

// Проверяет распространение бесконечности в производной
TEST(OperatorsTest, NonFiniteOperandDerivative) {
    const double inf = std::numeric_limits<double>::infinity();
    const TFunction f(
        [](double) { return 1.0; },
        [inf](double) { return inf; }, "f");
    EXPECT_TRUE(std::isinf((f + MakeIdent()).GetDeriv(2.0)));
}

// Проверяет переполнение произведения
TEST(OperatorsTest, ArithmeticOverflow) {
    const TFunction large = MakeConstant(1e308, "large");
    EXPECT_TRUE(std::isinf((large * large)(2.0)));
}

// Проверяет передачу исключения из функтора значения
TEST(OperatorsTest, ValueExceptionPropagation) {
    const TFunction f(
        [](double) -> double { throw std::runtime_error("Value failed"); },
        [](double) { return 0.0; }, "error");
    const TFunction h = f + MakeIdent();
    EXPECT_THROW(h(1.0), std::runtime_error);
}

// Проверяет передачу исключения из функтора производной
TEST(OperatorsTest, DerivativeExceptionPropagation) {
    const TFunction f(
        [](double x) { return x; },
        [](double) -> double { throw std::runtime_error("Derivative failed"); },
        "error");
    const TFunction h = f + MakeIdent();
    EXPECT_THROW(h.GetDeriv(1.0), std::runtime_error);
}
