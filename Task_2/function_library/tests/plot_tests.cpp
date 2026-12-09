#include "function.hpp"
#include "plot.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <locale>
#include <random>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace {

namespace fs = std::filesystem;

using ::testing::_;
using ::testing::InSequence;
using ::testing::Return;
using ::testing::StrictMock;

constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
constexpr double kInf = std::numeric_limits<double>::infinity();

// Создаёт функцию с заданными вычислителями
TFunction MakeFunction(
    TFunction::Evaluator value,
    TFunction::Evaluator derivative = [](double) { return 0.0; }
) {
    return TFunction(std::move(value), std::move(derivative), "test");
}

// Создаёт функцию с заранее заданными значениями в целых точках
TFunction MakeSampledFunction(std::vector<double> values) {
    return MakeFunction([values = std::move(values)](double x) {
        return values.at(static_cast<std::size_t>(x));
    });
}

// Считывает SVG без преобразования переводов строк
std::string ReadFile(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Failed to read test SVG");
    }
    return std::string(
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>()
    );
}

// Записывает содержимое файла для проверки его сохранности
void WriteFile(const fs::path& path, const std::string& content) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        throw std::runtime_error("Failed to prepare test file");
    }
    output << content;
    if (!output) {
        throw std::runtime_error("Failed to prepare test file");
    }
}

// Извлекает геометрию основной линии без CSS и других SVG-элементов
std::string CurvePath(const std::string& svg) {
    const std::size_t start = svg.find("<path class=\"svg-plot-line ");
    if (start == std::string::npos) {
        return {};
    }
    const std::size_t attribute = svg.find(" d=\"", start);
    if (attribute == std::string::npos) {
        return {};
    }
    const std::size_t begin = attribute + 4;
    const std::size_t end = svg.find('"', begin);
    return end == std::string::npos ? std::string{} : svg.substr(begin, end - begin);
}

// Считает независимые участки линии, игнорируя пустой путь
std::size_t CountSubpaths(const std::string& svg) {
    const std::string path = CurvePath(svg);

    if (path == "M0 0") {
        return 0;
    }

    return static_cast<std::size_t>(
        std::count(path.begin(), path.end(), 'M')
    );
}

// Считает реально нарисованные одиночные точки
std::size_t CountDots(const std::string& svg) {
    constexpr const char* marker = "<g class=\"svg-plot-dot\">";
    std::size_t count = 0;
    std::size_t position = 0;
    while ((position = svg.find(marker, position)) != std::string::npos) {
        ++count;
        position += std::char_traits<char>::length(marker);
    }
    return count;
}

// Восстанавливает глобальную локаль после эксперимента
class LocaleRestore {
public:
    LocaleRestore() : old_(std::locale()) {}
    ~LocaleRestore() { std::locale::global(old_); }

private:
    std::locale old_;
};

class CommaDecimal : public std::numpunct<char> {
protected:
    char do_decimal_point() const override { return ','; }
};

// Каждый тест работает в собственной временной папке
class PlotTest : public ::testing::Test {
protected:
    PlotTest() {
        std::random_device random;
        for (int i = 0; i < 32; ++i) {
            const auto time = std::chrono::steady_clock::now()
                                  .time_since_epoch().count();
            const fs::path candidate = fs::temp_directory_path() /
                ("function_library_plot_" + std::to_string(time) + "_" +
                 std::to_string(random()) + "_" + std::to_string(i));
            std::error_code error;
            if (fs::create_directory(candidate, error)) {
                directory_ = candidate;
                return;
            }
            if (error) {
                throw fs::filesystem_error("Failed to create test directory", candidate, error);
            }
        }
        throw std::runtime_error("Failed to allocate unique test directory");
    }

    ~PlotTest() override {
        std::error_code error;
        fs::remove_all(directory_, error);
    }

    std::string Filename(const std::string& name = "plot.svg") const {
        return (directory_ / name).string();
    }

    std::string PlotAndRead(
        const TFunction& function,
        double a = 0.0,
        double b = 4.0,
        int count = 5,
        const PlotOptions& options = PlotOptions{}
    ) const {
        const std::string filename = Filename();
        PlotSvg(function, a, b, count, filename, options);
        return ReadFile(filename);
    }

    fs::path directory_;
};

// Проверяет первую и последнюю точки выборки
TEST_F(PlotTest, TwoSamplesUseBothEndpoints) {
    StrictMock<::testing::MockFunction<double(double)>> value;
    {
        InSequence sequence;
        EXPECT_CALL(value, Call(-3.0)).WillOnce(Return(-3.0));
        EXPECT_CALL(value, Call(7.0)).WillOnce(Return(7.0));
    }
    const auto function = MakeFunction([&](double x) { return value.Call(x); });
    EXPECT_NO_THROW(PlotSvg(function, -3.0, 7.0, 2, Filename()));
}

// Проверяет равномерность выборки и порядок вычислений
TEST_F(PlotTest, UniformFiveSamples) {
    StrictMock<::testing::MockFunction<double(double)>> value;
    {
        InSequence sequence;
        EXPECT_CALL(value, Call(0.0)).WillOnce(Return(0.0));
        EXPECT_CALL(value, Call(1.0)).WillOnce(Return(1.0));
        EXPECT_CALL(value, Call(2.0)).WillOnce(Return(2.0));
        EXPECT_CALL(value, Call(3.0)).WillOnce(Return(3.0));
        EXPECT_CALL(value, Call(4.0)).WillOnce(Return(4.0));
    }
    const auto function = MakeFunction([&](double x) { return value.Call(x); });
    EXPECT_NO_THROW(PlotSvg(function, 0.0, 4.0, 5, Filename()));
}

// Проверяет выборку на дробном интервале
TEST_F(PlotTest, FractionalSamplingInterval) {
    std::vector<double> arguments;
    const auto function = MakeFunction([&](double x) {
        arguments.push_back(x);
        return x;
    });
    PlotSvg(function, -0.5, 0.5, 5, Filename());
    EXPECT_THAT(arguments, ::testing::ElementsAre(-0.5, -0.25, 0.0, 0.25, 0.5));
}

// Проверяет точное количество вызовов функции
TEST_F(PlotTest, ValueCalledExactlyPointCountTimes) {
    int calls = 0;
    const auto function = MakeFunction([&](double x) {
        ++calls;
        return x * x;
    });
    PlotSvg(function, -2.0, 2.0, 11, Filename());
    EXPECT_EQ(calls, 11);
}

// Производная не требуется для построения графика
TEST_F(PlotTest, DerivativeNeverEvaluated) {
    StrictMock<::testing::MockFunction<double(double)>> derivative;
    const auto function = MakeFunction(
        [](double x) { return x * x; },
        [&](double x) { return derivative.Call(x); }
    );
    EXPECT_CALL(derivative, Call(_)).Times(0);
    EXPECT_NO_THROW(PlotSvg(function, -1.0, 1.0, 5, Filename()));
}

// Ошибочные параметры отсекаются до вычислений
TEST_F(PlotTest, InvalidParametersDoNotEvaluateFunction) {
    StrictMock<::testing::MockFunction<double(double)>> value;
    const auto function = MakeFunction([&](double x) { return value.Call(x); });
    EXPECT_CALL(value, Call(_)).Times(0);
    EXPECT_THROW(PlotSvg(function, 1.0, 0.0, 5, Filename()), std::invalid_argument);
}

// Исключение вычислителя передаётся вызывающему коду
TEST_F(PlotTest, EvaluatorExceptionIsPropagated) {
    const auto function = MakeFunction([](double x) -> double {
        if (x == 2.0) {
            throw std::runtime_error("value failed");
        }
        return x;
    });
    EXPECT_THROW(PlotSvg(function, 0.0, 4.0, 5, Filename()), std::runtime_error);
    EXPECT_FALSE(fs::exists(Filename()));
}

// SVG содержит необходимую XML-структуру
TEST_F(PlotTest, ProducesSvgDocument) {
    const std::string svg = PlotAndRead(MakeFunction([](double x) { return x; }));
    EXPECT_EQ(svg.find("<?xml"), 0u);
    EXPECT_NE(svg.find("<svg "), std::string::npos);
    EXPECT_NE(svg.find("</svg>"), std::string::npos);
}

// Линейная функция образует один участок
TEST_F(PlotTest, LinearFunctionHasOneCurve) {
    const std::string svg = PlotAndRead(MakeFunction([](double x) { return 2 * x + 1; }));
    EXPECT_EQ(CountSubpaths(svg), 1u);
    EXPECT_EQ(CountDots(svg), 0u);
}

// Постоянная функция корректно отображается
TEST_F(PlotTest, ConstantFunctionHasOneCurve) {
    const std::string svg = PlotAndRead(MakeFunction([](double) { return 3.0; }));
    EXPECT_EQ(CountSubpaths(svg), 1u);
    EXPECT_EQ(CountDots(svg), 0u);
}

// Квадратичная функция создаёт непустую кривую
TEST_F(PlotTest, QuadraticFunctionHasCurve) {
    const std::string svg = PlotAndRead(MakeFunction([](double x) { return x * x; }));
    EXPECT_FALSE(CurvePath(svg).empty());
}

// Экспоненциальная функция создаёт непустую кривую
TEST_F(PlotTest, ExponentialFunctionHasCurve) {
    const std::string svg = PlotAndRead(MakeFunction([](double x) { return std::exp(x); }), -1, 1, 21);
    EXPECT_EQ(CountSubpaths(svg), 1u);
}

// Составная функция обрабатывается через общий интерфейс
TEST_F(PlotTest, CompositeFunctionHasCurve) {
    const auto function = MakeFunction([](double x) { return (x * x - 1) * (x + 2); });
    EXPECT_EQ(CountSubpaths(PlotAndRead(function, -3, 3, 31)), 1u);
}

// Отрицательные координаты поддерживаются
TEST_F(PlotTest, NegativeArgumentsAreSupported) {
    const auto function = MakeFunction([](double x) { return x; });
    EXPECT_EQ(CountSubpaths(PlotAndRead(function, -10, -1, 10)), 1u);
}

// Размер области построения по умолчанию равен 800 на 500
TEST_F(PlotTest, DefaultPlotDimensions) {
    const std::string svg = PlotAndRead(MakeFunction([](double x) { return x; }));
    EXPECT_NE(svg.find("width=\"800\" height=\"500\" class=\"svg-plot-axis\""),
              std::string::npos);
}

// Пользовательские размеры применяются к области построения
TEST_F(PlotTest, CustomPlotDimensions) {
    PlotOptions options;
    options.width = 640;
    options.height = 360;
    const std::string svg = PlotAndRead(MakeFunction([](double x) { return x; }), 0, 4, 5, options);
    EXPECT_NE(svg.find("width=\"640\" height=\"360\" class=\"svg-plot-axis\""),
              std::string::npos);
}

// На графике присутствуют подписи обеих осей
TEST_F(PlotTest, AxesHaveLabels) {
    const std::string svg = PlotAndRead(MakeFunction([](double x) { return x; }));
    EXPECT_NE(svg.find(">x</text>"), std::string::npos);
    EXPECT_NE(svg.find(">f(x)</text>"), std::string::npos);
}

// Подписи делений не содержат артефактов округления
TEST_F(PlotTest, AxisTickLabelsAvoidFloatingPointNoise) {
    const auto function = MakeFunction([](double x) { return x; });

    const std::string svg = PlotAndRead(
        function, -100.0, 100.0 + 1e-12, 5
    );

    EXPECT_NE(svg.find(">0</text>"), std::string::npos);
    EXPECT_EQ(svg.find("e-13</text>"), std::string::npos);
    EXPECT_EQ(svg.find("50.0000"), std::string::npos);
}

// Маленькие ненулевые значения сохраняются в подписях
TEST_F(PlotTest, SmallScaleTickLabelsRemainNonZero) {
    const auto function = MakeFunction([](double x) { return x; });

    const std::string svg = PlotAndRead(
        function, 0.0, 1e-10, 5
    );

    EXPECT_NE(svg.find(">5e-11</text>"), std::string::npos);
}

// Ось X содержит заданные крайние значения
TEST_F(PlotTest, XAxisIncludesIntervalBounds) {
    const std::string svg = PlotAndRead(MakeFunction([](double x) { return x; }), -2, 6, 9);
    EXPECT_NE(svg.find(">-2</text>"), std::string::npos);
    EXPECT_NE(svg.find(">6</text>"), std::string::npos);
}

// Постоянная функция не приводит к вырожденной оси Y
TEST_F(PlotTest, ConstantFunctionExpandsYRange) {
    const std::string svg = PlotAndRead(MakeFunction([](double) { return 0.0; }));
    EXPECT_EQ(CountSubpaths(svg), 1u);
    EXPECT_NE(CurvePath(svg).find(" 250"), std::string::npos);
}

// Положительные значения не заставляют включать ноль в масштаб Y
TEST_F(PlotTest, PositiveValuesUseTheirOwnYRange) {
    const std::string svg = PlotAndRead(MakeFunction([](double x) { return x + 10; }));
    EXPECT_NE(CurvePath(svg).find("M 0 500"), std::string::npos);
}

// Отрицательные значения также корректно масштабируются
TEST_F(PlotTest, NegativeValuesUseTheirOwnYRange) {
    const std::string svg = PlotAndRead(MakeFunction([](double x) { return x - 10; }));
    EXPECT_NE(CurvePath(svg).find("M 0 500"), std::string::npos);
}

// NaN разделяет непрерывные части графика
TEST_F(PlotTest, NaNCreatesGap) {
    const std::string svg = PlotAndRead(MakeSampledFunction({0, 1, kNaN, 3, 4}));
    EXPECT_EQ(CountSubpaths(svg), 2u);
    EXPECT_EQ(CountDots(svg), 0u);
}

// Положительная бесконечность разделяет участки
TEST_F(PlotTest, PositiveInfinityCreatesGap) {
    const std::string svg = PlotAndRead(MakeSampledFunction({0, 1, kInf, 3, 4}));
    EXPECT_EQ(CountSubpaths(svg), 2u);
}

// Отрицательная бесконечность разделяет участки
TEST_F(PlotTest, NegativeInfinityCreatesGap) {
    const std::string svg = PlotAndRead(MakeSampledFunction({0, 1, -kInf, 3, 4}));
    EXPECT_EQ(CountSubpaths(svg), 2u);
}

// Значения выше порога считаются разрывами
TEST_F(PlotTest, ValueAboveThresholdCreatesGap) {
    PlotOptions options;
    options.discontinuityThreshold = 10;
    const std::string svg = PlotAndRead(MakeSampledFunction({1, 2, 11, 3, 4}), 0, 4, 5, options);
    EXPECT_EQ(CountSubpaths(svg), 2u);
}

// Значения ниже отрицательного порога считаются разрывами
TEST_F(PlotTest, NegativeValueBeyondThresholdCreatesGap) {
    PlotOptions options;
    options.discontinuityThreshold = 10;
    const std::string svg = PlotAndRead(MakeSampledFunction({1, 2, -11, 3, 4}), 0, 4, 5, options);
    EXPECT_EQ(CountSubpaths(svg), 2u);
}

// Значение точно на границе порога остаётся допустимым
TEST_F(PlotTest, ValueEqualToThresholdIsValid) {
    PlotOptions options;
    options.discontinuityThreshold = 10;
    const std::string svg = PlotAndRead(MakeSampledFunction({1, 2, 10, 3, 4}), 0, 4, 5, options);
    EXPECT_EQ(CountSubpaths(svg), 1u);
}

// Отрицательное значение на границе порога остаётся допустимым
TEST_F(PlotTest, NegativeThresholdBoundaryIsValid) {
    PlotOptions options;
    options.discontinuityThreshold = 10;
    const std::string svg = PlotAndRead(MakeSampledFunction({1, 2, -10, 3, 4}), 0, 4, 5, options);
    EXPECT_EQ(CountSubpaths(svg), 1u);
}

// Единственная допустимая точка отображается кружком
TEST_F(PlotTest, OneValidSampleProducesDot) {
    const std::string svg = PlotAndRead(MakeSampledFunction({kNaN, kNaN, 5, kNaN, kNaN}));
    EXPECT_EQ(CountDots(svg), 1u);
    EXPECT_EQ(CountSubpaths(svg), 0u);
}

// Две изолированные точки отображаются отдельно
TEST_F(PlotTest, TwoIsolatedSamplesProduceTwoDots) {
    const std::string svg = PlotAndRead(MakeSampledFunction({kNaN, 1, kNaN, 3, kNaN}));
    EXPECT_EQ(CountDots(svg), 2u);
    EXPECT_EQ(CountSubpaths(svg), 0u);
}

// Валидные края с разрывом посередине не соединяются
TEST_F(PlotTest, IsolatedEndpointsProduceDots) {
    const std::string svg = PlotAndRead(MakeSampledFunction({1, kNaN, kNaN, kNaN, 4}));
    EXPECT_EQ(CountDots(svg), 2u);
    EXPECT_EQ(CountSubpaths(svg), 0u);
}

// Разрыв перед линией не создаёт лишний участок
TEST_F(PlotTest, LeadingInvalidPointIsIgnored) {
    const std::string svg = PlotAndRead(MakeSampledFunction({kNaN, 1, 2, 3, 4}));
    EXPECT_EQ(CountSubpaths(svg), 1u);
    EXPECT_EQ(CountDots(svg), 0u);
}

// Разрыв после линии не создаёт лишний участок
TEST_F(PlotTest, TrailingInvalidPointIsIgnored) {
    const std::string svg = PlotAndRead(MakeSampledFunction({0, 1, 2, 3, kNaN}));
    EXPECT_EQ(CountSubpaths(svg), 1u);
    EXPECT_EQ(CountDots(svg), 0u);
}

// Несколько последовательных разрывов разделяют участки один раз
TEST_F(PlotTest, ConsecutiveInvalidPointsSeparateSegments) {
    const std::string svg = PlotAndRead(MakeSampledFunction({0, 1, kNaN, kNaN, 4, 5}), 0, 5, 6);
    EXPECT_EQ(CountSubpaths(svg), 2u);
}

// Для обычной кривой не создаются отдельные точки
TEST_F(PlotTest, ContinuousCurveHasNoDots) {
    const std::string svg = PlotAndRead(MakeSampledFunction({1, 2, 3, 4, 5}));
    EXPECT_EQ(CountDots(svg), 0u);
}

// Недопустимое значение не влияет на вертикальный масштаб
TEST_F(PlotTest, InvalidValuesDoNotExpandYRange) {
    PlotOptions options;
    options.discontinuityThreshold = 10;
    const std::string svg = PlotAndRead(MakeSampledFunction({1, 2, 1000000, 3, 4}), 0, 4, 5, options);
    EXPECT_EQ(CountSubpaths(svg), 2u);
    EXPECT_NE(CurvePath(svg).find("M 0 500"), std::string::npos);
}

// График без единого допустимого значения построить нельзя
TEST_F(PlotTest, AllNaNSamplesAreRejected) {
    const auto function = MakeFunction([](double) { return kNaN; });
    EXPECT_THROW(PlotSvg(function, 0, 4, 5, Filename()), std::domain_error);
    EXPECT_FALSE(fs::exists(Filename()));
}

// Все бесконечные значения также недопустимы
TEST_F(PlotTest, AllInfiniteSamplesAreRejected) {
    const auto function = MakeFunction([](double) { return kInf; });
    EXPECT_THROW(PlotSvg(function, 0, 4, 5, Filename()), std::domain_error);
    EXPECT_FALSE(fs::exists(Filename()));
}

// Все значения за порогом приводят к domain_error
TEST_F(PlotTest, AllSamplesOutsideThresholdAreRejected) {
    PlotOptions options;
    options.discontinuityThreshold = 10;
    const auto function = MakeFunction([](double) { return 100.0; });
    EXPECT_THROW(PlotSvg(function, 0, 4, 5, Filename(), options), std::domain_error);
}

// Пустой и обратный интервалы недопустимы
TEST_F(PlotTest, InvalidIntervalOrderingIsRejected) {
    const auto function = MakeFunction([](double x) { return x; });
    EXPECT_THROW(PlotSvg(function, 1, 1, 5, Filename()), std::invalid_argument);
    EXPECT_THROW(PlotSvg(function, 2, 1, 5, Filename()), std::invalid_argument);
}

// Неограниченные и неопределённые границы недопустимы
TEST_F(PlotTest, NonFiniteIntervalIsRejected) {
    const auto function = MakeFunction([](double x) { return x; });
    EXPECT_THROW(PlotSvg(function, kNaN, 1, 5, Filename()), std::invalid_argument);
    EXPECT_THROW(PlotSvg(function, 0, kNaN, 5, Filename()), std::invalid_argument);
    EXPECT_THROW(PlotSvg(function, -kInf, 1, 5, Filename()), std::invalid_argument);
    EXPECT_THROW(PlotSvg(function, 0, kInf, 5, Filename()), std::invalid_argument);
}

// Переполнение ширины интервала обнаруживается до вычислений
TEST_F(PlotTest, OverflowingXRangeIsRejected) {
    const double limit = std::numeric_limits<double>::max();
    const auto function = MakeFunction([](double x) { return x; });
    EXPECT_THROW(PlotSvg(function, -limit, limit, 5, Filename()), std::overflow_error);
}

// Для построения необходимо хотя бы две точки
TEST_F(PlotTest, TooFewSamplesAreRejected) {
    const auto function = MakeFunction([](double x) { return x; });
    EXPECT_THROW(PlotSvg(function, 0, 1, -1, Filename()), std::invalid_argument);
    EXPECT_THROW(PlotSvg(function, 0, 1, 0, Filename()), std::invalid_argument);
    EXPECT_THROW(PlotSvg(function, 0, 1, 1, Filename()), std::invalid_argument);
}

// Пустой путь к выходному файлу недопустим
TEST_F(PlotTest, EmptyFilenameIsRejected) {
    const auto function = MakeFunction([](double x) { return x; });
    EXPECT_THROW(PlotSvg(function, 0, 1, 5, ""), std::invalid_argument);
}

// Порог разрывов должен быть строго положительным
TEST_F(PlotTest, NonPositiveThresholdIsRejected) {
    const auto function = MakeFunction([](double x) { return x; });
    PlotOptions options;
    options.discontinuityThreshold = 0;
    EXPECT_THROW(PlotSvg(function, 0, 1, 5, Filename(), options), std::invalid_argument);
    options.discontinuityThreshold = -1;
    EXPECT_THROW(PlotSvg(function, 0, 1, 5, Filename(), options), std::invalid_argument);
}

// Порог разрывов должен быть конечным
TEST_F(PlotTest, NonFiniteThresholdIsRejected) {
    const auto function = MakeFunction([](double x) { return x; });
    PlotOptions options;
    options.discontinuityThreshold = kNaN;
    EXPECT_THROW(PlotSvg(function, 0, 1, 5, Filename(), options), std::invalid_argument);
    options.discontinuityThreshold = kInf;
    EXPECT_THROW(PlotSvg(function, 0, 1, 5, Filename(), options), std::invalid_argument);
}

// Слишком маленькие или большие размеры недопустимы
TEST_F(PlotTest, OutOfRangeDimensionsAreRejected) {
    const auto function = MakeFunction([](double x) { return x; });
    PlotOptions options;
    options.width = 0.5;
    EXPECT_THROW(PlotSvg(function, 0, 1, 5, Filename(), options), std::invalid_argument);
    options.width = 800;
    options.height = 1e6 + 1;
    EXPECT_THROW(PlotSvg(function, 0, 1, 5, Filename(), options), std::invalid_argument);
}

// Неопределённые размеры недопустимы
TEST_F(PlotTest, NonFiniteDimensionsAreRejected) {
    const auto function = MakeFunction([](double x) { return x; });
    PlotOptions options;
    options.width = kInf;
    EXPECT_THROW(PlotSvg(function, 0, 1, 5, Filename(), options), std::invalid_argument);
    options.width = 800;
    options.height = kNaN;
    EXPECT_THROW(PlotSvg(function, 0, 1, 5, Filename(), options), std::invalid_argument);
}

// Переполнение разности значений Y обнаруживается
TEST_F(PlotTest, OverflowingYRangeIsRejected) {
    const double limit = std::numeric_limits<double>::max();
    PlotOptions options;
    options.discontinuityThreshold = limit;
    const auto function = MakeSampledFunction({-limit, limit});
    EXPECT_THROW(PlotSvg(function, 0, 1, 2, Filename(), options), std::overflow_error);
}

// Расширение постоянного значения тоже проверяет переполнение
TEST_F(PlotTest, ConstantNearMaximumYIsRejected) {
    const double limit = std::numeric_limits<double>::max();
    PlotOptions options;
    options.discontinuityThreshold = limit;
    const auto function = MakeFunction([limit](double) { return limit; });
    EXPECT_THROW(PlotSvg(function, 0, 1, 2, Filename(), options), std::overflow_error);
}

// Отсутствующий родительский каталог вызывает ошибку записи
TEST_F(PlotTest, MissingParentDirectoryRaisesIOError) {
    const auto function = MakeFunction([](double x) { return x; });
    const std::string path = Filename("missing/plot.svg");
    EXPECT_THROW(PlotSvg(function, 0, 1, 5, path), std::ios_base::failure);
}

// Нельзя использовать имя каталога в качестве выходного файла
TEST_F(PlotTest, DirectoryAsFilenameRaisesIOError) {
    const auto function = MakeFunction([](double x) { return x; });
    EXPECT_THROW(PlotSvg(function, 0, 1, 5, directory_.string()), std::ios_base::failure);
}

// Успешная запись перезаписывает существующий файл
TEST_F(PlotTest, ExistingFileIsOverwrittenOnSuccess) {
    const auto function = MakeFunction([](double x) { return x; });
    WriteFile(Filename(), "OLD CONTENT");
    PlotSvg(function, 0, 1, 5, Filename());
    const std::string svg = ReadFile(Filename());
    EXPECT_NE(svg, "OLD CONTENT");
    EXPECT_EQ(svg.find("<?xml"), 0u);
}

// Некорректные параметры не изменяют существующий файл
TEST_F(PlotTest, InvalidParametersPreserveExistingFile) {
    const auto function = MakeFunction([](double x) { return x; });
    WriteFile(Filename(), "KEEP THIS CONTENT");
    EXPECT_THROW(PlotSvg(function, 1, 0, 5, Filename()), std::invalid_argument);
    EXPECT_EQ(ReadFile(Filename()), "KEEP THIS CONTENT");
}

// Исключение вычислителя не изменяет существующий файл
TEST_F(PlotTest, EvaluatorExceptionPreservesExistingFile) {
    const auto function = MakeFunction([](double) -> double {
        throw std::runtime_error("value error");
    });
    WriteFile(Filename(), "KEEP THIS CONTENT");
    EXPECT_THROW(PlotSvg(function, 0, 1, 5, Filename()), std::runtime_error);
    EXPECT_EQ(ReadFile(Filename()), "KEEP THIS CONTENT");
}

// Полностью недопустимая выборка не изменяет существующий файл
TEST_F(PlotTest, InvalidSamplesPreserveExistingFile) {
    const auto function = MakeFunction([](double) { return kNaN; });
    WriteFile(Filename(), "KEEP THIS CONTENT");
    EXPECT_THROW(PlotSvg(function, 0, 1, 5, Filename()), std::domain_error);
    EXPECT_EQ(ReadFile(Filename()), "KEEP THIS CONTENT");
}

// Повторное построение даёт идентичный файл
TEST_F(PlotTest, RepeatedPlotIsByteIdentical) {
    const auto function = MakeFunction([](double x) { return x * x + 0.25; });
    const std::string first = PlotAndRead(function, -2, 2, 17);
    const std::string second = PlotAndRead(function, -2, 2, 17);
    EXPECT_EQ(first, second);
}

// Имя выходного файла не влияет на содержимое SVG
TEST_F(PlotTest, DifferentFileNamesProduceSameSvg) {
    const auto function = MakeFunction([](double x) { return x; });
    PlotSvg(function, 0, 4, 5, Filename("first.svg"));
    PlotSvg(function, 0, 4, 5, Filename("second.svg"));
    EXPECT_EQ(ReadFile(Filename("first.svg")), ReadFile(Filename("second.svg")));
}

// SVG не зависит от глобального десятичного разделителя
TEST_F(PlotTest, GlobalCommaLocaleDoesNotChangeSvg) {
    const auto function = MakeFunction([](double x) { return x * 0.3 + 0.7; });
    const std::string original = PlotAndRead(function, -1, 1, 7);
    {
        LocaleRestore restore;
        std::locale::global(std::locale(std::locale::classic(), new CommaDecimal));
        const std::string alternative = PlotAndRead(function, -1, 1, 7);
        EXPECT_EQ(original, alternative);
    }
}

// Двоичные SVG-файлы не должны быть пустыми
TEST_F(PlotTest, OutputFileIsNotEmpty) {
    const auto function = MakeFunction([](double x) { return x; });
    PlotSvg(function, 0, 4, 5, Filename());
    EXPECT_GT(fs::file_size(Filename()), 0u);
}

}  // namespace
