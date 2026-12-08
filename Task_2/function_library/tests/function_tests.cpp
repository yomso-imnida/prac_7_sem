#include "function.hpp"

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
        [](double x) { return 2.0 * x; },
        "x^2"
    );
}

// Создаёт тестовую функцию f(x) = 2x + 1
TFunction MakeLinear() {
    return TFunction(
        [](double x) { return 2.0 * x + 1.0; },
        [](double) { return 2.0; },
        "2*x + 1"
    );
}

}  // namespace

// Проверяет вычисление значений функции
TEST(TFunctionTest, EvaluateValue) {
    const TFunction f = MakeSquare();

    EXPECT_DOUBLE_EQ(f(-3.0), 9.0);
    EXPECT_DOUBLE_EQ(f(0.0), 0.0);
    EXPECT_DOUBLE_EQ(f(2.0), 4.0);
    EXPECT_DOUBLE_EQ(f(2.5), 6.25);
}

// Проверяет вычисление производной
TEST(TFunctionTest, EvaluateDerivative) {
    const TFunction f = MakeSquare();

    EXPECT_DOUBLE_EQ(f.GetDeriv(-3.0), -6.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(0.0), 0.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(2.0), 4.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(2.5), 5.0);
}

// Проверяет строковое представление функции
TEST(TFunctionTest, ToString) {
    const TFunction f = MakeSquare();

    EXPECT_EQ(f.ToString(), "x^2");
}

// Проверяет вызов методов у константного объекта
TEST(TFunctionTest, ConstMethods) {
    const TFunction f = MakeLinear();

    EXPECT_DOUBLE_EQ(f(3.0), 7.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(3.0), 2.0);
    EXPECT_EQ(f.ToString(), "2*x + 1");
}

// Проверяет конструктор копирования
TEST(TFunctionTest, CopyConstructor) {
    const TFunction original = MakeSquare();
    const TFunction copy(original);

    EXPECT_DOUBLE_EQ(copy(3.0), 9.0);
    EXPECT_DOUBLE_EQ(copy.GetDeriv(3.0), 6.0);
    EXPECT_EQ(copy.ToString(), "x^2");
}

// Проверяет копирующее присваивание
TEST(TFunctionTest, CopyAssignment) {
    const TFunction original = MakeSquare();
    TFunction copy = MakeLinear();

    copy = original;

    EXPECT_DOUBLE_EQ(copy(3.0), 9.0);
    EXPECT_DOUBLE_EQ(copy.GetDeriv(3.0), 6.0);
    EXPECT_EQ(copy.ToString(), "x^2");
}

// Проверяет конструктор перемещения
TEST(TFunctionTest, MoveConstructor) {
    TFunction original = MakeSquare();
    const TFunction moved(std::move(original));

    EXPECT_DOUBLE_EQ(moved(3.0), 9.0);
    EXPECT_DOUBLE_EQ(moved.GetDeriv(3.0), 6.0);
    EXPECT_EQ(moved.ToString(), "x^2");
}

// Проверяет перемещающее присваивание
TEST(TFunctionTest, MoveAssignment) {
    TFunction original = MakeSquare();
    TFunction moved = MakeLinear();

    moved = std::move(original);

    EXPECT_DOUBLE_EQ(moved(3.0), 9.0);
    EXPECT_DOUBLE_EQ(moved.GetDeriv(3.0), 6.0);
    EXPECT_EQ(moved.ToString(), "x^2");
}

// Проверяет работу копии после уничтожения исходного объекта
TEST(TFunctionTest, CopySurvivesOriginalDestruction) {
    std::unique_ptr<TFunction> copy;

    {
        const TFunction original = MakeSquare();
        copy = std::make_unique<TFunction>(original);
    }  // Исходный объект уничтожается здесь

    EXPECT_DOUBLE_EQ((*copy)(3.0), 9.0);
    EXPECT_DOUBLE_EQ(copy->GetDeriv(3.0), 6.0);
    EXPECT_EQ(copy->ToString(), "x^2");
}

// Проверяет независимость копии от присваивания исходному объекту
TEST(TFunctionTest, CopyIndependentOfReassignment) {
    TFunction original = MakeSquare();
    const TFunction copy = original;

    original = MakeLinear();

    EXPECT_DOUBLE_EQ(original(3.0), 7.0);
    EXPECT_DOUBLE_EQ(copy(3.0), 9.0);
    EXPECT_DOUBLE_EQ(copy.GetDeriv(3.0), 6.0);
    EXPECT_EQ(copy.ToString(), "x^2");
}

// Проверяет запрет создания функции без функтора значения
TEST(TFunctionTest, EmptyValueEvaluator) {
    EXPECT_THROW(
        TFunction(
            TFunction::Evaluator{},
            [](double) { return 1.0; },
            "empty"
        ),
        std::invalid_argument
    );
}

// Проверяет запрет создания функции без функтора производной
TEST(TFunctionTest, EmptyDerivativeEvaluator) {
    EXPECT_THROW(
        TFunction(
            [](double x) { return x; },
            TFunction::Evaluator{},
            "empty"
        ),
        std::invalid_argument
    );
}

// Проверяет запрет создания функции без обоих функторов
TEST(TFunctionTest, BothEvaluatorsEmpty) {
    EXPECT_THROW(
        TFunction(
            TFunction::Evaluator{},
            TFunction::Evaluator{},
            "empty"
        ),
        std::invalid_argument
    );
}

// Проверяет возможность создания функции с пустой строкой
TEST(TFunctionTest, EmptyRepresentation) {
    const TFunction f(
        [](double x) { return x; },
        [](double) { return 1.0; },
        ""
    );

    EXPECT_DOUBLE_EQ(f(2.0), 2.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(2.0), 1.0);
    EXPECT_TRUE(f.ToString().empty());
}

// Проверяет сохранение NaN при вычислении функции и производной
TEST(TFunctionTest, ReturnsNaN) {
    const double nan = std::numeric_limits<double>::quiet_NaN();

    const TFunction f(
        [nan](double) { return nan; },
        [nan](double) { return nan; },
        "nan"
    );

    EXPECT_TRUE(std::isnan(f(1.0)));
    EXPECT_TRUE(std::isnan(f.GetDeriv(1.0)));
}

// Проверяет сохранение бесконечностей и их знаков
TEST(TFunctionTest, ReturnsInfinity) {
    const double infinity =
        std::numeric_limits<double>::infinity();

    const TFunction f(
        [infinity](double) { return infinity; },
        [infinity](double) { return -infinity; },
        "inf"
    );

    EXPECT_TRUE(std::isinf(f(1.0)));
    EXPECT_GT(f(1.0), 0.0);

    EXPECT_TRUE(std::isinf(f.GetDeriv(1.0)));
    EXPECT_LT(f.GetDeriv(1.0), 0.0);
}

// Проверяет передачу исключения из функтора значения
TEST(TFunctionTest, PropagatesEvaluatorException) {
    const TFunction f(
        [](double) -> double {
            throw std::runtime_error("Value error");
        },
        [](double) { return 1.0; },
        "error"
    );

    EXPECT_THROW(f(1.0), std::runtime_error);
}

// Проверяет передачу исключения из функтора производной
TEST(TFunctionTest, PropagatesDerivativeException) {
    const TFunction f(
        [](double x) { return x; },
        [](double) -> double {
            throw std::runtime_error("Derivative error");
        },
        "error"
    );

    EXPECT_THROW(f.GetDeriv(1.0), std::runtime_error);
}

// Проверяет, что ToString возвращает независимую копию строки
TEST(TFunctionTest, ToStringReturnsIndependentString) {
    const TFunction f = MakeSquare();

    std::string representation = f.ToString();
    representation = "changed";

    EXPECT_EQ(f.ToString(), "x^2");
}
