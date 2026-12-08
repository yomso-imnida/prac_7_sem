#pragma once

#include <functional>
#include <string>

// Универсальный класс для представления функции одной переменной
class TFunction {
public:
    using Evaluator = std::function<double(double)>;

    // Создаёт функцию из функторов значения, производной и строки
    TFunction(Evaluator value,
              Evaluator derivative,
              std::string representation);

    // Вычисляет значение функции в точке x
    double operator()(double x) const;

    // Вычисляет производную функции в точке x
    double GetDeriv(double x) const;

    // Возвращает строковое представление функции
    std::string ToString() const;

private:
    Evaluator value_;             // Функтор значения функции
    Evaluator derivative_;        // Функтор производной
    std::string representation_;  // Строковое представление
};
