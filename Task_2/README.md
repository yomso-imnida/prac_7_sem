# Задание 2. Библиотека математических функций

Библиотека на C++17 для создания и комбинирования математических функций одной переменной, вычисления их значений и производных, приближённого поиска корней и построения графиков в формате SVG.

## Возможности

- Создание базовых математических функций через фабрику
- Регистрация пользовательских типов функций
- Вычисление значения функции и её производной
- Арифметические операции `+`, `-`, `*`, `/` над функциями
- Получение строкового представления составных выражений
- Приближённый поиск корня градиентным методом
- Построение SVG-графиков с обработкой разрывов
- Автоматическое тестирование с помощью Google Test и Google Mock

## Структура проекта

```text
Task_2/
├── README.md
└── function_library/
    ├── CMakeLists.txt
    ├── .clang-format
    ├── include/
    │   ├── basic_functions/
    │   ├── function.hpp
    │   ├── factory.hpp
    │   ├── registration.hpp
    │   ├── operators.hpp
    │   ├── root_finder.hpp
    │   └── plot.hpp
    ├── src/
    ├── tests/
    ├── examples/
    │   └── main.cpp
    └── third_party/
        └── signalsmith_plot/
```

- `include/` — публичные интерфейсы библиотеки
- `include/basic_functions/` — реализация создателей базовых функций
- `src/` — исходные файлы библиотеки
- `tests/` — модульные тесты
- `examples/` — пример использования всех основных возможностей
- `third_party/signalsmith_plot/` — библиотека построения SVG-графиков

## Требования

- Компилятор с поддержкой C++17
- CMake версии 3.20 или новее
- Git для загрузки Google Test при первой конфигурации с тестами

Для тестирования используется Google Test / Google Mock версии `v1.18.0`, загружаемый через CMake FetchContent.

Для построения графиков используется Signalsmith Plot. Его исходный файл включён в репозиторий, поэтому отдельная установка не требуется.

## Сборка

Все команды в этом разделе выполняются из каталога `Task_2/function_library`.

Для настройки проекта:

```bash
cmake -S . -B build
```

Для сборки:

```bash
cmake --build build --parallel
```

В результате создаётся статическая библиотека `libfunction_library.a`, исполняемый пример `function_library_example` и, при включённом тестировании, `function_library_tests`.

Если тестирование не требуется, можно настроить сборку отдельно:

```bash
cmake -S . -B build -DBUILD_TESTING=OFF
```

Для повторного включения тестов:

```bash
cmake -S . -B build -DBUILD_TESTING=ON
```

## Тестирование

Для запуска всех тестов:

```bash
ctest --test-dir build --output-on-failure
```

Тесты проверяют:

- Вычисление значений и производных
- Создание базовых функций
- Работу фабрики и регистрацию функций
- Корректность арифметических операций
- Время жизни составных выражений
- Обработку неподдерживаемых типов
- Производные сложных выражений
- Поиск корней и обработку некорректных параметров
- Построение SVG, обработку разрывов и детерминированность результата

## Базовые функции

Фабрика, создаваемая через `CreateDefaultFactory()`, поддерживает пять типов функций:

| Имя | Функция | Параметр |
|---|---|---|
| `ident` | `f(x) = x` | Не требуется |
| `const` | `f(x) = c` | Значение `c` |
| `power` | `f(x) = x^p` | Показатель степени `p` |
| `exp` | `f(x) = exp(x)` | Не требуется |
| `polynomial` | `f(x) = c0 + c1*x + ... + cn*x^n` | Коэффициенты |

Коэффициенты полинома задаются в порядке возрастания степеней.

Например, для `f(x) = x^2 - 4` используются коэффициенты `{-4.0, 0.0, 1.0}`.

### Создание функций

```cpp
#include "registration.hpp"

int main() {
    FunctionFactory factory = CreateDefaultFactory();

    auto identity = factory.Create("ident");
    auto constant = factory.Create("const", 3.0);
    auto power = factory.Create("power", 2.0);
    auto exponential = factory.Create("exp");
    auto polynomial = factory.Create(
        "polynomial", {-4.0, 0.0, 1.0}
    );
}
```

Метод `Create()` возвращает `std::unique_ptr<const TFunction>`.

Для добавления собственного типа функции используется метод `Register()`.

## Вычисление значений и производных

Класс `TFunction` предоставляет три основных метода:

- `operator()(double x)` — значение функции в точке
- `GetDeriv(double x)` — значение производной
- `ToString()` — строковое представление функции

Пример:

```cpp
auto function = factory.Create("power", 2.0);

double value = (*function)(3.0);       // 9
double derivative = function->GetDeriv(3.0); // 6
```

## Арифметические операции

Над объектами `TFunction` поддерживаются операции сложения, вычитания, умножения и деления.

```cpp
#include "operators.hpp"

TFunction sum = *identity + *power;
TFunction difference = *power - *constant;
TFunction product = *identity * *exponential;
TFunction quotient = *constant / *identity;
```

Для составных выражений автоматически формируются вычислители значения и аналитической производной.

Операнды составных выражений хранятся через `std::shared_ptr`, поэтому выражения могут существовать независимо от исходных объектов.

`ToString()` для составных выражений возвращает полное представление со скобками.

Арифметические операции между `TFunction` и неподдерживаемыми типами приводят к `std::logic_error`.

## Поиск корня

Для приближённого поиска корня используется функция:

```cpp
double FindRoot(
    const TFunction& function,
    double x0,
    double step,
    int iterations
);
```

Реализован градиентный спуск для минимизации:

`0.5 * f(x)^2`

На каждой итерации используется формула:

`x_next = x - step * f(x) * f'(x)`

Пример:

```cpp
auto polynomial = factory.Create(
    "polynomial", {-4.0, 0.0, 1.0}
);

double root = FindRoot(*polynomial, 2.5, 0.01, 100);
```

Для функции `x^2 - 4` при указанных параметрах получается приближение положительного корня `x = 2`.

Метод выполняет заданное количество итераций и не проверяет достижение сходимости. Успешное нахождение корня зависит от выбора начального приближения и шага.

## Построение графиков

Для сохранения графика используется функция:

```cpp
void PlotSvg(
    const TFunction& function,
    double a,
    double b,
    int pointCount,
    const std::string& filename,
    const PlotOptions& options = PlotOptions{}
);
```

Параметры:

- `function` — математическая функция
- `a`, `b` — границы интервала, `a < b`
- `pointCount` — количество точек выборки, не менее двух
- `filename` — путь к выходному SVG-файлу
- `options` — дополнительные настройки

Пример:

```cpp
#include "plot.hpp"

PlotSvg(
    *polynomial,
    -4.0,
    4.0,
    401,
    "polynomial.svg"
);
```

Параметры графика можно изменить через `PlotOptions`:

```cpp
PlotOptions options;
options.width = 1000;
options.height = 600;
options.discontinuityThreshold = 100.0;

PlotSvg(
    *polynomial,
    -4.0,
    4.0,
    401,
    "custom_plot.svg",
    options
);
```

Графики строятся по равномерной выборке на заданном интервале.

Значения `NaN`, бесконечности и значения, модуль которых превышает `discontinuityThreshold`, исключаются из изображения. Между допустимыми участками создаются разрывы.

Если ни одна точка не является допустимой, выбрасывается `std::domain_error`.

Путь к выходному файлу должен указывать на существующий родительский каталог.

## Пример использования

Файл `function_library/examples/main.cpp` демонстрирует:

1. Создание всех пяти базовых функций через фабрику
2. Вычисление значений и производных
3. Арифметические операции над функциями
4. Поиск корня полинома
5. Построение трёх SVG-графиков

После сборки пример запускается из каталога `function_library`:

```bash
./build/function_library_example
```

Программа выводит результаты вычислений в терминал и сохраняет графики в каталог:

```text
build/plot_examples/
├── polynomial.svg
├── exponential.svg
└── reciprocal.svg
```

## Используемые библиотеки

- **Google Test / Google Mock** — модульное тестирование, версия `v1.18.0`
- **Signalsmith Plot** — генерация SVG-графиков

Signalsmith Plot включён в `third_party/signalsmith_plot/` на условиях лицензии 0BSD. Информация об исходной версии и локальных изменениях содержится в `third_party/signalsmith_plot/README.md`.
