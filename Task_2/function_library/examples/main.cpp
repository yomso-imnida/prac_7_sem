#include "operators.hpp"
#include "plot.hpp"
#include "registration.hpp"
#include "root_finder.hpp"

#include <filesystem>
#include <iomanip>
#include <iostream>
#include <stdexcept>

int main() {
    // Создаём фабрику со стандартными математическими функциями
    FunctionFactory factory = CreateDefaultFactory();

    auto identity = factory.Create("ident");
    auto constant = factory.Create("const", 1.0);
    auto power = factory.Create("power", 2.0);
    auto exponential = factory.Create("exp");
    auto polynomial = factory.Create("polynomial", {-4.0, 0.0, 1.0});

    const double x = 2.0;

    // Вычисляем значения и производные базовых функций
    std::cout << std::setprecision(10);

    std::cout << "Basic functions:\n";

    std::cout << identity->ToString() << ": f(" << x << ") = " << (*identity)(x) << ", f'(" << x
              << ") = " << identity->GetDeriv(x) << '\n';

    std::cout << constant->ToString() << ": f(" << x << ") = " << (*constant)(x) << ", f'(" << x
              << ") = " << constant->GetDeriv(x) << '\n';

    std::cout << power->ToString() << ": f(" << x << ") = " << (*power)(x) << ", f'(" << x
              << ") = " << power->GetDeriv(x) << '\n';

    std::cout << exponential->ToString() << ": f(" << x << ") = " << (*exponential)(x) << ", f'("
              << x << ") = " << exponential->GetDeriv(x) << '\n';

    std::cout << polynomial->ToString() << ": f(" << x << ") = " << (*polynomial)(x) << ", f'(" << x
              << ") = " << polynomial->GetDeriv(x) << '\n';

    // Создаём составные выражения с арифметическими операторами
    TFunction sum = *polynomial + *constant;
    TFunction difference = *power - *constant;
    TFunction product = *identity * *exponential;
    TFunction quotient = *constant / *identity;

    std::cout << "\nArithmetic operations:\n";

    std::cout << sum.ToString() << " = " << sum(x) << '\n';

    std::cout << difference.ToString() << " = " << difference(x) << '\n';

    std::cout << product.ToString() << " = " << product(x) << '\n';

    std::cout << quotient.ToString() << " = " << quotient(x) << '\n';

    // Проверяем исключение при неподдерживаемом типе
    try {
        (void)(*identity + "abc");
    } catch (const std::logic_error& error) {
        std::cout << "\nUnsupported operand: " << error.what() << '\n';
    }

    // Проверяем производную составного выражения
    std::cout << "\nComposite derivative:\n";
    std::cout << sum.ToString() << "\nf'(" << x << ") = " << sum.GetDeriv(x) << '\n';

    // Ищем положительный корень функции x^2 - 4
    const double root = FindRoot(*polynomial, 2.5, 0.01, 100);

    std::cout << "\nRoot finding:\n";
    std::cout << "Root approximation: " << root << '\n';
    std::cout << "f(root) = " << (*polynomial)(root) << '\n';

    // Создаём каталог для SVG-графиков
    const std::filesystem::path outputDir = "build/plot_examples";
    std::filesystem::create_directories(outputDir);

    // Строим графики полинома, экспоненты и функции с разрывом
    PlotSvg(*polynomial, -4.0, 4.0, 401, (outputDir / "polynomial.svg").string());

    PlotSvg(*exponential, -2.0, 2.0, 401, (outputDir / "exponential.svg").string());

    PlotSvg(quotient, -4.0, 4.0, 401, (outputDir / "reciprocal.svg").string());

    std::cout << "\nSVG plots saved to: " << outputDir.string() << '\n';

    return 0;
}
