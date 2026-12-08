#pragma once

#include "function.hpp"

// Ищет приближение корня градиентным спуском по 0.5 * f(x)^2
// x0 должен быть конечным, step - конечным и положительным,
// iterations - неотрицательным. Иначе выбрасывается std::invalid_argument
// При нуле итераций возвращает x0. Сходимость не проверяется;
// исключения исходной функции передаются вызывающему коду
double FindRoot(const TFunction& function,
                double x0,
                double step,
                int iterations);
