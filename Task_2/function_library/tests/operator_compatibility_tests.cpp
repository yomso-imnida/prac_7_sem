#include "operators.hpp"

#include <gtest/gtest.h>

#include <complex>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

struct CustomType {};

// Запрещает копирование, чтобы проверить передачу по ссылке
struct NonCopyable {
    NonCopyable() = default;
    NonCopyable(const NonCopyable&) = delete;
    NonCopyable& operator=(const NonCopyable&) = delete;
};

// Собственные арифметические операторы другого класса
struct CustomNumber {
    int value;
};

CustomNumber operator+(CustomNumber lhs, CustomNumber rhs) {
    return {lhs.value + rhs.value};
}

CustomNumber operator-(CustomNumber lhs, CustomNumber rhs) {
    return {lhs.value - rhs.value};
}

CustomNumber operator*(CustomNumber lhs, CustomNumber rhs) {
    return {lhs.value * rhs.value};
}

CustomNumber operator/(CustomNumber lhs, CustomNumber rhs) {
    return {lhs.value / rhs.value};
}

// Создаёт функцию для проверки выбора перегрузок
TFunction MakeIdent() {
    return TFunction(
        [](double x) { return x; },
        [](double) { return 1.0; }, "x");
}

// Проверяет все операторы с чужим типом в обоих порядках
template <typename T>
void CheckUnsupported(const T& value) {
    const TFunction f = MakeIdent();
    EXPECT_THROW(f + value, std::logic_error);
    EXPECT_THROW(value + f, std::logic_error);
    EXPECT_THROW(f - value, std::logic_error);
    EXPECT_THROW(value - f, std::logic_error);
    EXPECT_THROW(f * value, std::logic_error);
    EXPECT_THROW(value * f, std::logic_error);
    EXPECT_THROW(f / value, std::logic_error);
    EXPECT_THROW(value / f, std::logic_error);
}

// Проверяет доступность оператора + на этапе компиляции
template <typename L, typename R, typename = void>
struct HasAddition : std::false_type {};
template <typename L, typename R>
struct HasAddition<L, R, std::void_t<decltype(
    std::declval<L>() + std::declval<R>())>> : std::true_type {};

// Проверяет доступность оператора - на этапе компиляции
template <typename L, typename R, typename = void>
struct HasSubtraction : std::false_type {};
template <typename L, typename R>
struct HasSubtraction<L, R, std::void_t<decltype(
    std::declval<L>() - std::declval<R>())>> : std::true_type {};

// Проверяет доступность оператора * на этапе компиляции
template <typename L, typename R, typename = void>
struct HasMultiplication : std::false_type {};
template <typename L, typename R>
struct HasMultiplication<L, R, std::void_t<decltype(
    std::declval<L>() * std::declval<R>())>> : std::true_type {};

// Проверяет доступность оператора / на этапе компиляции
template <typename L, typename R, typename = void>
struct HasDivision : std::false_type {};
template <typename L, typename R>
struct HasDivision<L, R, std::void_t<decltype(
    std::declval<L>() / std::declval<R>())>> : std::true_type {};

// Обычные операторы между функциями должны возвращать TFunction
static_assert(std::is_same_v<decltype(std::declval<const TFunction&>() +
                                      std::declval<const TFunction&>()), TFunction>);
static_assert(std::is_same_v<decltype(std::declval<const TFunction&>() -
                                      std::declval<const TFunction&>()), TFunction>);
static_assert(std::is_same_v<decltype(std::declval<const TFunction&>() *
                                      std::declval<const TFunction&>()), TFunction>);
static_assert(std::is_same_v<decltype(std::declval<const TFunction&>() /
                                      std::declval<const TFunction&>()), TFunction>);

// Неподдерживаемые операции компилируются и возвращают TFunction
static_assert(std::is_same_v<decltype(std::declval<TFunction>() + 2), TFunction>);
static_assert(std::is_same_v<decltype(2 - std::declval<TFunction>()), TFunction>);
static_assert(std::is_same_v<decltype(std::declval<TFunction>() * 2.5), TFunction>);
static_assert(std::is_same_v<decltype(2.5 / std::declval<TFunction>()), TFunction>);

// Операции между посторонними типами не становятся допустимыми
static_assert(HasAddition<TFunction, TFunction>::value);
static_assert(HasAddition<TFunction, int>::value);
static_assert(HasAddition<int, TFunction>::value);
static_assert(HasAddition<int, int>::value);
static_assert(!HasAddition<CustomType, CustomType>::value);
static_assert(!HasAddition<CustomType, NonCopyable>::value);
static_assert(!HasSubtraction<CustomType, NonCopyable>::value);
static_assert(!HasMultiplication<CustomType, NonCopyable>::value);
static_assert(!HasDivision<CustomType, NonCopyable>::value);

// Сохраняются типы стандартных арифметических операций
static_assert(std::is_same_v<decltype(2 + 3), int>);
static_assert(std::is_same_v<decltype(7 - 2), int>);
static_assert(std::is_same_v<decltype(2.5 * 4.0), double>);
static_assert(std::is_same_v<decltype(10 / 2), int>);

} // namespace

// Проверяет несовместимость с int
TEST(OperatorCompatibilityTests, IntegerOperand) {
    CheckUnsupported(5);
}

// Проверяет несовместимость с double
TEST(OperatorCompatibilityTests, DoubleOperand) {
    CheckUnsupported(2.5);
}

// Проверяет несовместимость с bool
TEST(OperatorCompatibilityTests, BoolOperand) {
    CheckUnsupported(true);
}

// Проверяет несовместимость с char
TEST(OperatorCompatibilityTests, CharOperand) {
    CheckUnsupported('A');
}

// Проверяет строковый литерал в обоих порядках
TEST(OperatorCompatibilityTests, StringLiteralOperand) {
    CheckUnsupported("abc");
}

// Проверяет несовместимость со std::string
TEST(OperatorCompatibilityTests, StringOperand) {
    CheckUnsupported(std::string("abc"));
}

// Проверяет несовместимость со std::vector
TEST(OperatorCompatibilityTests, VectorOperand) {
    CheckUnsupported(std::vector<double>{1.0, 2.0});
}

// Проверяет несовместимость с обычным указателем
TEST(OperatorCompatibilityTests, PointerOperand) {
    int value = 5;
    CheckUnsupported(&value);
}

// Проверяет несовместимость с unique_ptr
TEST(OperatorCompatibilityTests, UniquePtrOperand) {
    CheckUnsupported(std::make_unique<int>(5));
}

// Проверяет несовместимость с пользовательским классом
TEST(OperatorCompatibilityTests, CustomOperand) {
    CheckUnsupported(CustomType{});
}

// Проверяет некопируемый неподдерживаемый тип
TEST(OperatorCompatibilityTests, NonCopyableOperand) {
    CheckUnsupported(NonCopyable{});
}

// Проверяет, что неизвестный тип не требует вычисления функции
TEST(OperatorCompatibilityTests, UnsupportedOperationDoesNotEvaluate) {
    int calls = 0;
    const TFunction f(
        [&](double x) { ++calls; return x; },
        [&](double) { ++calls; return 1.0; }, "x");
    EXPECT_THROW(f + CustomType{}, std::logic_error);
    EXPECT_EQ(calls, 0);
}

// Проверяет, что обычные операторы работают между TFunction
TEST(OperatorCompatibilityTests, FunctionOperators) {
    const TFunction f = MakeIdent();
    const TFunction g = MakeIdent();
    EXPECT_DOUBLE_EQ((f + g)(2.0), 4.0);
    EXPECT_DOUBLE_EQ((f - g)(2.0), 0.0);
    EXPECT_DOUBLE_EQ((f * g)(2.0), 4.0);
    EXPECT_DOUBLE_EQ((f / g)(2.0), 1.0);
}

// Проверяет операции с временными и константными объектами
TEST(OperatorCompatibilityTests, ConstAndTemporaryFunctions) {
    const TFunction f = MakeIdent();
    EXPECT_DOUBLE_EQ((f + MakeIdent())(2.0), 4.0);
    EXPECT_DOUBLE_EQ((MakeIdent() - f)(2.0), 0.0);
    EXPECT_DOUBLE_EQ((MakeIdent() * MakeIdent())(2.0), 4.0);
    EXPECT_DOUBLE_EQ((f / MakeIdent())(2.0), 1.0);
}

// Проверяет обычную арифметику целых чисел
TEST(OperatorCompatibilityTests, BuiltInIntegerArithmetic) {
    EXPECT_EQ(2 + 3, 5);
    EXPECT_EQ(7 - 2, 5);
    EXPECT_EQ(2 * 4, 8);
    EXPECT_EQ(10 / 2, 5);
}

// Проверяет обычную арифметику вещественных чисел
TEST(OperatorCompatibilityTests, BuiltInFloatingPointArithmetic) {
    EXPECT_DOUBLE_EQ(2.5 + 1.5, 4.0);
    EXPECT_DOUBLE_EQ(2.5 - 1.5, 1.0);
    EXPECT_DOUBLE_EQ(2.5 * 4.0, 10.0);
    EXPECT_DOUBLE_EQ(10.0 / 4.0, 2.5);
}

// Проверяет сложение строк
TEST(OperatorCompatibilityTests, StringConcatenation) {
    EXPECT_EQ(std::string("hello") + std::string(" world"), "hello world");
}

// Проверяет сложение строки и строкового литерала
TEST(OperatorCompatibilityTests, StringLiteralConcatenation) {
    EXPECT_EQ(std::string("hello") + " world", "hello world");
}

// Проверяет обычные операторы комплексных чисел
TEST(OperatorCompatibilityTests, ComplexArithmetic) {
    const std::complex<double> a(2.0, 3.0);
    const std::complex<double> b(1.0, -1.0);
    EXPECT_EQ(a + b, std::complex<double>(3.0, 2.0));
    EXPECT_EQ(a - b, std::complex<double>(1.0, 4.0));
    EXPECT_EQ(a * b, std::complex<double>(5.0, 1.0));
}

// Проверяет сложение итератора с числом и разность итераторов
TEST(OperatorCompatibilityTests, IteratorArithmetic) {
    std::vector<int> values{10, 20, 30, 40};
    const auto it = values.begin();
    EXPECT_EQ(*(it + 2), 30);
    EXPECT_EQ(values.end() - it, 4);
}

// Проверяет арифметику указателей внутри массива
TEST(OperatorCompatibilityTests, PointerArithmetic) {
    int values[] = {10, 20, 30};
    int* first = values;
    EXPECT_EQ(*(first + 2), 30);
    EXPECT_EQ((first + 2) - first, 2);
}

// Проверяет собственные арифметические операторы другого класса
TEST(OperatorCompatibilityTests, CustomClassArithmetic) {
    const CustomNumber a{10};
    const CustomNumber b{2};
    EXPECT_EQ((a + b).value, 12);
    EXPECT_EQ((a - b).value, 8);
    EXPECT_EQ((a * b).value, 20);
    EXPECT_EQ((a / b).value, 5);
}
