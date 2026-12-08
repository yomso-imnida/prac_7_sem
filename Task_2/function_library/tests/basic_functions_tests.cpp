#include "basic_functions/constant.hpp"
#include "basic_functions/exp.hpp"
#include "basic_functions/format_utils.hpp"
#include "basic_functions/ident.hpp"
#include "basic_functions/polynomial.hpp"
#include "basic_functions/power.hpp"

#include <gtest/gtest.h>

#include <any>
#include <cmath>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace {

// Создаёт полином из примера задания
TFunction MakeExamplePolynomial() {
    return CreatePolynomial(std::any{std::vector<double>{7.0, 0.0, 3.0, 15.0}});
}

} // namespace

// Проверяет значения тождественной функции
TEST(BasicFunctionsTest, IdentValue) {
    const TFunction f = CreateIdent(std::any{});
    EXPECT_DOUBLE_EQ(f(-5.0), -5.0);
    EXPECT_DOUBLE_EQ(f(0.0), 0.0);
    EXPECT_DOUBLE_EQ(f(3.5), 3.5);
}

// Проверяет постоянную производную тождественной функции
TEST(BasicFunctionsTest, IdentDerivative) {
    const TFunction f = CreateIdent(std::any{});
    EXPECT_DOUBLE_EQ(f.GetDeriv(-5.0), 1.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(0.0), 1.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(3.5), 1.0);
}

// Проверяет строку тождественной функции
TEST(BasicFunctionsTest, IdentToString) {
    EXPECT_EQ(CreateIdent(std::any{}).ToString(), "x");
}

// Проверяет запрет лишних параметров у ident
TEST(BasicFunctionsTest, IdentRejectsParameters) {
    EXPECT_THROW(CreateIdent(std::any{0.0}), std::invalid_argument);
}

// Проверяет значения положительной, отрицательной и нулевой констант
TEST(BasicFunctionsTest, ConstantValue) {
    EXPECT_DOUBLE_EQ(CreateConstant(std::any{5.0})(100.0), 5.0);
    EXPECT_DOUBLE_EQ(CreateConstant(std::any{-2.5})(-100.0), -2.5);
    EXPECT_DOUBLE_EQ(CreateConstant(std::any{0.0})(1.0), 0.0);
}

// Проверяет нулевую производную константы
TEST(BasicFunctionsTest, ConstantDerivative) {
    const TFunction f = CreateConstant(std::any{5.0});
    EXPECT_DOUBLE_EQ(f.GetDeriv(-1.0), 0.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(0.0), 0.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(3.0), 0.0);
}

// Проверяет компактное представление констант
TEST(BasicFunctionsTest, ConstantToString) {
    EXPECT_EQ(CreateConstant(std::any{3.5}).ToString(), "3.5");
    EXPECT_EQ(CreateConstant(std::any{-2.0}).ToString(), "-2");
    EXPECT_EQ(CreateConstant(std::any{0.0}).ToString(), "0");
}

// Проверяет отсутствие обязательного параметра
TEST(BasicFunctionsTest, ConstantMissingParameter) {
    EXPECT_THROW(CreateConstant(std::any{}), std::invalid_argument);
}

// Проверяет строгую проверку типа параметра
TEST(BasicFunctionsTest, ConstantWrongParameterType) {
    EXPECT_THROW(CreateConstant(std::any{5}), std::invalid_argument);
    EXPECT_THROW(CreateConstant(std::any{std::string("5")}), std::invalid_argument);
    EXPECT_THROW(CreateConstant(std::any{std::vector<double>{5.0}}), std::invalid_argument);
}

// Проверяет отказ от неконечных параметров
TEST(BasicFunctionsTest, ConstantNonFiniteParameter) {
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(CreateConstant(std::any{inf}), std::invalid_argument);
    EXPECT_THROW(CreateConstant(std::any{-inf}), std::invalid_argument);
    EXPECT_THROW(CreateConstant(std::any{nan}), std::invalid_argument);
}

// Проверяет запись -0.0 и сохранение знака самого числа
TEST(BasicFunctionsTest, ConstantNegativeZero) {
    const TFunction f = CreateConstant(std::any{-0.0});
    EXPECT_EQ(f.ToString(), "0");
    EXPECT_TRUE(std::signbit(f(1.0)));
}

// Проверяет вычисление положительной целой степени
TEST(BasicFunctionsTest, PowerPositiveExponent) {
    const TFunction f = CreatePower(std::any{3.0});
    EXPECT_DOUBLE_EQ(f(2.0), 8.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(2.0), 12.0);
}

// Проверяет отрицательную степень
TEST(BasicFunctionsTest, PowerNegativeExponent) {
    const TFunction f = CreatePower(std::any{-1.0});
    EXPECT_DOUBLE_EQ(f(2.0), 0.5);
    EXPECT_DOUBLE_EQ(f.GetDeriv(2.0), -0.25);
}

// Проверяет дробную степень
TEST(BasicFunctionsTest, PowerFractionalExponent) {
    const TFunction f = CreatePower(std::any{0.5});
    EXPECT_DOUBLE_EQ(f(4.0), 2.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(4.0), 0.25);
}

// Проверяет особый случай нулевой степени
TEST(BasicFunctionsTest, PowerZeroExponent) {
    const TFunction f = CreatePower(std::any{0.0});
    EXPECT_DOUBLE_EQ(f(0.0), 1.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(0.0), 0.0);
    EXPECT_DOUBLE_EQ(f(-3.0), 1.0);
    EXPECT_EQ(f.ToString(), "x^0");
}

// Проверяет особый случай первой степени
TEST(BasicFunctionsTest, PowerUnitExponent) {
    const TFunction f = CreatePower(std::any{1.0});
    EXPECT_DOUBLE_EQ(f(0.0), 0.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(0.0), 1.0);
    EXPECT_DOUBLE_EQ(f(-3.0), -3.0);
    EXPECT_EQ(f.ToString(), "x^1");
}

// Проверяет отрицательное основание с целой степенью
TEST(BasicFunctionsTest, PowerNegativeBase) {
    const TFunction square = CreatePower(std::any{2.0});
    EXPECT_DOUBLE_EQ(square(-3.0), 9.0);
    EXPECT_DOUBLE_EQ(square.GetDeriv(-3.0), -6.0);
}

// Проверяет аргумент вне вещественной области определения
TEST(BasicFunctionsTest, PowerOutsideDomain) {
    const TFunction f = CreatePower(std::any{0.5});
    EXPECT_TRUE(std::isnan(f(-1.0)));
    EXPECT_TRUE(std::isnan(f.GetDeriv(-1.0)));
}

// Проверяет бесконечности в нуле при отрицательной степени
TEST(BasicFunctionsTest, PowerSingularity) {
    const TFunction f = CreatePower(std::any{-1.0});
    EXPECT_TRUE(std::isinf(f(0.0)));
    EXPECT_GT(f(0.0), 0.0);
    EXPECT_TRUE(std::isinf(f.GetDeriv(0.0)));
    EXPECT_LT(f.GetDeriv(0.0), 0.0);
}

// Проверяет строковое представление степеней
TEST(BasicFunctionsTest, PowerToString) {
    EXPECT_EQ(CreatePower(std::any{2.0}).ToString(), "x^2");
    EXPECT_EQ(CreatePower(std::any{-2.0}).ToString(), "x^(-2)");
    EXPECT_EQ(CreatePower(std::any{0.5}).ToString(), "x^0.5");
    EXPECT_EQ(CreatePower(std::any{-0.5}).ToString(), "x^(-0.5)");
}

// Проверяет отсутствие обязательного показателя
TEST(BasicFunctionsTest, PowerMissingParameter) {
    EXPECT_THROW(CreatePower(std::any{}), std::invalid_argument);
}

// Проверяет строгую проверку типа показателя
TEST(BasicFunctionsTest, PowerWrongParameterType) {
    EXPECT_THROW(CreatePower(std::any{2}), std::invalid_argument);
    EXPECT_THROW(CreatePower(std::any{std::string("2")}), std::invalid_argument);
}

// Проверяет отказ от неконечных показателей
TEST(BasicFunctionsTest, PowerNonFiniteExponent) {
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(CreatePower(std::any{inf}), std::invalid_argument);
    EXPECT_THROW(CreatePower(std::any{-inf}), std::invalid_argument);
    EXPECT_THROW(CreatePower(std::any{nan}), std::invalid_argument);
}

// Проверяет значения экспоненты
TEST(BasicFunctionsTest, ExpValue) {
    const TFunction f = CreateExp(std::any{});
    EXPECT_DOUBLE_EQ(f(0.0), 1.0);
    EXPECT_NEAR(f(1.0), std::exp(1.0), 1e-14);
    EXPECT_NEAR(f(-1.0), std::exp(-1.0), 1e-14);
}

// Проверяет совпадение значения и производной экспоненты
TEST(BasicFunctionsTest, ExpDerivative) {
    const TFunction f = CreateExp(std::any{});
    EXPECT_DOUBLE_EQ(f.GetDeriv(-1.0), f(-1.0));
    EXPECT_DOUBLE_EQ(f.GetDeriv(0.0), f(0.0));
    EXPECT_DOUBLE_EQ(f.GetDeriv(1.0), f(1.0));
}

// Проверяет переполнение экспоненты
TEST(BasicFunctionsTest, ExpOverflow) {
    const TFunction f = CreateExp(std::any{});
    EXPECT_TRUE(std::isinf(f(1000.0)));
    EXPECT_TRUE(std::isinf(f.GetDeriv(1000.0)));
}

// Проверяет очень маленькие результаты экспоненты
TEST(BasicFunctionsTest, ExpUnderflow) {
    const TFunction f = CreateExp(std::any{});
    EXPECT_DOUBLE_EQ(f(-1000.0), 0.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(-1000.0), 0.0);
}

// Проверяет строковое представление экспоненты
TEST(BasicFunctionsTest, ExpToString) {
    EXPECT_EQ(CreateExp(std::any{}).ToString(), "exp(x)");
}

// Проверяет запрет параметров для экспоненты
TEST(BasicFunctionsTest, ExpRejectsParameters) {
    EXPECT_THROW(CreateExp(std::any{1.0}), std::invalid_argument);
}

// Проверяет значения полинома из задания
TEST(BasicFunctionsTest, PolynomialValue) {
    const TFunction f = MakeExamplePolynomial();
    EXPECT_DOUBLE_EQ(f(-2.0), -101.0);
    EXPECT_DOUBLE_EQ(f(-1.0), -5.0);
    EXPECT_DOUBLE_EQ(f(0.0), 7.0);
    EXPECT_DOUBLE_EQ(f(1.0), 25.0);
    EXPECT_DOUBLE_EQ(f(2.0), 139.0);
}

// Проверяет аналитическую производную полинома
TEST(BasicFunctionsTest, PolynomialDerivative) {
    const TFunction f = MakeExamplePolynomial();
    EXPECT_DOUBLE_EQ(f.GetDeriv(-2.0), 168.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(-1.0), 39.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(0.0), 0.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(1.0), 51.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(2.0), 192.0);
}

// Проверяет значение и производную полинома в нуле
TEST(BasicFunctionsTest, PolynomialAtZero) {
    const TFunction f = CreatePolynomial(std::any{std::vector<double>{5.0, 7.0, 9.0}});
    EXPECT_DOUBLE_EQ(f(0.0), 5.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(0.0), 7.0);
}

// Проверяет полином нулевой степени
TEST(BasicFunctionsTest, PolynomialConstant) {
    const TFunction f = CreatePolynomial(std::any{std::vector<double>{5.0}});
    EXPECT_DOUBLE_EQ(f(2.0), 5.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(2.0), 0.0);
    EXPECT_EQ(f.ToString(), "5");
}

// Проверяет полином первой степени
TEST(BasicFunctionsTest, PolynomialLinear) {
    const TFunction f = CreatePolynomial(std::any{std::vector<double>{2.0, -3.0}});
    EXPECT_DOUBLE_EQ(f(4.0), -10.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(4.0), -3.0);
    EXPECT_EQ(f.ToString(), "2 - 3*x");
}

// Проверяет нулевой полином
TEST(BasicFunctionsTest, PolynomialAllZeros) {
    const TFunction f = CreatePolynomial(std::any{std::vector<double>{0.0, 0.0, 0.0}});
    EXPECT_DOUBLE_EQ(f(5.0), 0.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(5.0), 0.0);
    EXPECT_EQ(f.ToString(), "0");
}

// Проверяет удаление старших нулевых коэффициентов
TEST(BasicFunctionsTest, PolynomialTrailingZeros) {
    const TFunction f = CreatePolynomial(std::any{std::vector<double>{1.0, 2.0, 0.0, 0.0}});
    EXPECT_DOUBLE_EQ(f(3.0), 7.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(3.0), 2.0);
    EXPECT_EQ(f.ToString(), "1 + 2*x");
}

// Проверяет сохранение внутренних нулевых коэффициентов
TEST(BasicFunctionsTest, PolynomialInternalZeros) {
    const TFunction f = CreatePolynomial(std::any{std::vector<double>{1.0, 0.0, 3.0, 0.0}});
    EXPECT_DOUBLE_EQ(f(2.0), 13.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(2.0), 12.0);
    EXPECT_EQ(f.ToString(), "1 + 3*x^2");
}

// Проверяет сохранение маленького ненулевого коэффициента
TEST(BasicFunctionsTest, PolynomialSmallCoefficient) {
    const TFunction f = CreatePolynomial(std::any{std::vector<double>{1.0, 0.0, 1e-10}});
    EXPECT_EQ(f.ToString(), "1 + 1e-10*x^2");
    EXPECT_DOUBLE_EQ(f.GetDeriv(0.0), 0.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(1.0), 2e-10);
}

// Проверяет форматирование знаков, степеней и коэффициентов
TEST(BasicFunctionsTest, PolynomialToString) {
    EXPECT_EQ(MakeExamplePolynomial().ToString(), "7 + 3*x^2 + 15*x^3");
    EXPECT_EQ(CreatePolynomial(std::any{std::vector<double>{0.0, 1.0}}).ToString(), "x");
    EXPECT_EQ(CreatePolynomial(std::any{std::vector<double>{0.0, -1.0}}).ToString(), "-x");
    EXPECT_EQ(CreatePolynomial(std::any{std::vector<double>{-1.0, 1.0, -1.0}}).ToString(), "-1 + x - x^2");
    EXPECT_EQ(CreatePolynomial(std::any{std::vector<double>{-2.0, 0.0, -1.0}}).ToString(), "-2 - x^2");
}

// Проверяет запрет пустого вектора коэффициентов
TEST(BasicFunctionsTest, PolynomialEmptyCoefficients) {
    EXPECT_THROW(CreatePolynomial(std::any{std::vector<double>{}}), std::invalid_argument);
}

// Проверяет неверный тип параметра полинома
TEST(BasicFunctionsTest, PolynomialWrongParameterType) {
    EXPECT_THROW(CreatePolynomial(std::any{2.0}), std::invalid_argument);
    EXPECT_THROW(CreatePolynomial(std::any{std::vector<int>{1, 2}}), std::invalid_argument);
}

// Проверяет отсутствие коэффициентов
TEST(BasicFunctionsTest, PolynomialMissingParameter) {
    EXPECT_THROW(CreatePolynomial(std::any{}), std::invalid_argument);
}

// Проверяет запрет неконечных коэффициентов
TEST(BasicFunctionsTest, PolynomialNonFiniteCoefficients) {
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(CreatePolynomial(std::any{std::vector<double>{1.0, inf}}), std::invalid_argument);
    EXPECT_THROW(CreatePolynomial(std::any{std::vector<double>{1.0, -inf}}), std::invalid_argument);
    EXPECT_THROW(CreatePolynomial(std::any{std::vector<double>{nan, 2.0}}), std::invalid_argument);
}

// Проверяет создание полинома с большими конечными коэффициентами
TEST(BasicFunctionsTest, PolynomialLargeCoefficients) {
    const TFunction f = CreatePolynomial(std::any{std::vector<double>{0.0, 0.0, 1e308}});
    EXPECT_DOUBLE_EQ(f(0.5), 2.5e307);
    EXPECT_DOUBLE_EQ(f(1.0), 1e308);
}

// Проверяет отсутствие преждевременного переполнения производной
TEST(BasicFunctionsTest, PolynomialDerivativeAvoidsPrematureOverflow) {
    const TFunction f = CreatePolynomial(std::any{std::vector<double>{0.0, 0.0, 1e308}});
    EXPECT_DOUBLE_EQ(f.GetDeriv(0.0), 0.0);
    EXPECT_NEAR(f.GetDeriv(0.25), 5e307, 1e294);
    EXPECT_NEAR(f.GetDeriv(0.5), 1e308, 1e294);
}

// Проверяет переполнение при вычислении производной
TEST(BasicFunctionsTest, PolynomialDerivativeOverflow) {
    const TFunction f = CreatePolynomial(std::any{std::vector<double>{0.0, 0.0, 1e308}});
    EXPECT_TRUE(std::isinf(f.GetDeriv(1.0)));
}

// Проверяет компактную запись целых чисел
TEST(BasicFunctionsTest, FormatInteger) {
    EXPECT_EQ(detail::FormatDouble(2.0), "2");
    EXPECT_EQ(detail::FormatDouble(-2.0), "-2");
}

// Проверяет форматирование дробных чисел
TEST(BasicFunctionsTest, FormatFraction) {
    EXPECT_EQ(detail::FormatDouble(2.5), "2.5");
    EXPECT_EQ(detail::FormatDouble(-3.25), "-3.25");
}

// Проверяет нормализацию отрицательного нуля
TEST(BasicFunctionsTest, FormatNegativeZero) {
    EXPECT_EQ(detail::FormatDouble(-0.0), "0");
    EXPECT_EQ(detail::FormatDouble(0.0), "0");
}

// Проверяет научную запись маленького числа
TEST(BasicFunctionsTest, FormatSmallNumber) {
    EXPECT_EQ(detail::FormatDouble(1e-7), "1e-07");
    EXPECT_EQ(detail::FormatDouble(1.23e-10), "1.23e-10");
}

// Проверяет научную запись большого числа
TEST(BasicFunctionsTest, FormatLargeNumber) {
    EXPECT_EQ(detail::FormatDouble(1e20), "1e+20");
    EXPECT_EQ(detail::FormatDouble(1e100), "1e+100");
}

// Проверяет сохранение значащих цифр при форматировании
TEST(BasicFunctionsTest, FormatPrecision) {
    EXPECT_EQ(detail::FormatDouble(0.123456789123456), "0.123456789123456");
}

// Проверяет независимость константы от исходного параметра
TEST(BasicFunctionsTest, ConstantOwnsParameter) {
    std::any params = 3.0;
    const TFunction f = CreateConstant(params);
    params = 5.0;
    EXPECT_DOUBLE_EQ(f(1.0), 3.0);
}

// Проверяет независимость степени от исходного параметра
TEST(BasicFunctionsTest, PowerOwnsParameter) {
    std::any params = 2.0;
    const TFunction f = CreatePower(params);
    params.reset();
    EXPECT_DOUBLE_EQ(f(3.0), 9.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(3.0), 6.0);
}

// Проверяет независимость полинома от исходного вектора
TEST(BasicFunctionsTest, PolynomialOwnsCoefficients) {
    std::vector<double> coefficients{1.0, 2.0, 3.0};
    const TFunction f = CreatePolynomial(std::any{coefficients});
    coefficients[2] = 100.0;
    EXPECT_DOUBLE_EQ(f(2.0), 17.0);
    EXPECT_DOUBLE_EQ(f.GetDeriv(2.0), 14.0);
}

// Проверяет копию полинома после уничтожения оригинала
TEST(BasicFunctionsTest, PolynomialCopySurvivesDestruction) {
    TFunction copy = MakeExamplePolynomial();
    {
        const TFunction original = MakeExamplePolynomial();
        copy = original;
    }
    EXPECT_DOUBLE_EQ(copy(2.0), 139.0);
    EXPECT_DOUBLE_EQ(copy.GetDeriv(2.0), 192.0);
    EXPECT_EQ(copy.ToString(), "7 + 3*x^2 + 15*x^3");
}

// Проверяет копию полинома после присваивания оригиналу
TEST(BasicFunctionsTest, PolynomialCopySurvivesReassignment) {
    TFunction original = MakeExamplePolynomial();
    const TFunction copy = original;
    original = CreatePolynomial(std::any{std::vector<double>{10.0}});
    EXPECT_DOUBLE_EQ(copy(2.0), 139.0);
    EXPECT_DOUBLE_EQ(copy.GetDeriv(2.0), 192.0);
    EXPECT_DOUBLE_EQ(original(2.0), 10.0);
}
