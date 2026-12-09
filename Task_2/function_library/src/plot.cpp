#include "plot.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#include <plot.h>

namespace {

struct SamplePoint {
    double x;
    double y;
    bool valid;
};

struct SampleSet {
    std::vector<SamplePoint> points;
    double minY = std::numeric_limits<double>::infinity();
    double maxY = -std::numeric_limits<double>::infinity();
};

// Проверяет корректность и вычислимость диапазона оси
void ValidateAxisRange(double minValue, double maxValue) {
    if (!std::isfinite(minValue) || !std::isfinite(maxValue) ||
        !(minValue < maxValue) ||
        !std::isfinite(maxValue - minValue)) {
        throw std::overflow_error("Plot axis range is not representable");
    }
}

// Проверяет параметры построения до вычисления функции
void ValidateParameters(
    double a,
    double b,
    int pointCount,
    const std::string& filename,
    const PlotOptions& options
) {
    if (!std::isfinite(a) || !std::isfinite(b) || !(a < b)) {
        throw std::invalid_argument("Invalid plotting interval");
    }

    if (pointCount < 2) {
        throw std::invalid_argument("Point count must be at least 2");
    }

    if (filename.empty()) {
        throw std::invalid_argument("Output filename must not be empty");
    }

    if (!std::isfinite(options.discontinuityThreshold) ||
        options.discontinuityThreshold <= 0.0) {
        throw std::invalid_argument("Invalid discontinuity threshold");
    }

    const auto validDimension = [](double value) {
        return std::isfinite(value) &&
               value >= 1.0 &&
               value <= 1e6;
    };

    if (!validDimension(options.width) ||
        !validDimension(options.height)) {
        throw std::invalid_argument("Invalid plot dimensions");
    }

    ValidateAxisRange(a, b);
}

// Вычисляет координату точки без накопления ошибки шага
double SampleCoordinate(double a, double b, int index, int pointCount) {
    if (index == 0) {
        return a;
    }

    if (index == pointCount - 1) {
        return b;
    }

    const double ratio =
        static_cast<double>(index) / static_cast<double>(pointCount - 1);

    return a + (b - a) * ratio;
}

// Определяет, можно ли использовать значение при построении
bool IsValidSample(double y, double threshold) {
    return std::isfinite(y) && std::abs(y) <= threshold;
}

// Вычисляет ровно pointCount значений функции
SampleSet CollectSamples(
    const TFunction& function,
    double a,
    double b,
    int pointCount,
    double threshold
) {
    SampleSet result;
    result.points.reserve(static_cast<std::size_t>(pointCount));

    bool hasValidSamples = false;

    for (int i = 0; i < pointCount; ++i) {
        const double x = SampleCoordinate(a, b, i, pointCount);
        const double y = function(x);
        const bool valid = IsValidSample(y, threshold);

        result.points.push_back({x, y, valid});

        if (valid) {
            hasValidSamples = true;
            result.minY = std::min(result.minY, y);
            result.maxY = std::max(result.maxY, y);
        }
    }

    if (!hasValidSamples) {
        throw std::domain_error("No valid samples for plotting");
    }

    return result;
}

// Расширяет вертикальный диапазон для постоянной функции
void ExpandConstantRange(double& minY, double& maxY) {
    if (minY != maxY) {
        return;
    }

    const double value = minY;
    const double delta = std::max(1.0, std::abs(value) * 0.05);

    minY = value - delta;
    maxY = value + delta;
}

// Форматирует подпись деления независимо от локали
std::string FormatTick(double value, double axisSpan) {
    // Убираем погрешность вычислений около нуля
    if (std::abs(value) <= 1e-12 * axisSpan) {
        value = 0.0;
    }

    char buffer[128];

    const auto result = std::to_chars(
        buffer,
        buffer + sizeof(buffer),
        value,
        std::chars_format::general,
        8
    );

    if (result.ec != std::errc{}) {
        throw std::runtime_error("Failed to format axis tick");
    }

    return std::string(buffer, result.ptr);
}

// Настраивает диапазон, пять делений и подпись оси
void ConfigureAxis(
    signalsmith::plot::Axis& axis,
    double minValue,
    double maxValue,
    const std::string& label
) {
    axis.blank();
    axis.linear(minValue, maxValue);
    axis.label(label);

    const double span = maxValue - minValue;

    for (int i = 0; i <= 4; ++i) {
        double value;

        if (i == 0) {
            value = minValue;
        } else if (i == 4) {
            value = maxValue;
        } else {
            value = minValue + span * (static_cast<double>(i) / 4.0);
        }

        axis.major(value, FormatTick(value, span));
    }
}

// Добавляет непрерывные участки и одиночные точки
void AddSamplesToLine(
    signalsmith::plot::Line2D& line,
    const std::vector<SamplePoint>& samples
) {
    for (std::size_t i = 0; i < samples.size(); ++i) {
        const SamplePoint& sample = samples[i];

        if (!sample.valid) {
            line.cut();
            continue;
        }

        const bool hasPrevious =
            i > 0 && samples[i - 1].valid;

        const bool hasNext =
            i + 1 < samples.size() && samples[i + 1].valid;

        if (!hasPrevious && !hasNext) {
            line.dot(sample.x, sample.y, 2.5);
        } else {
            line.add(sample.x, sample.y);
        }
    }
}

// Сначала формирует SVG в памяти, затем записывает файл
void WriteSvg(
    signalsmith::plot::Plot2D& plot,
    const std::string& filename
) {
    signalsmith::plot::PlotStyle style;
    style.scale = 1.0;
    style.precision = 100.0;
    style.lineWidth = 1.5;

    std::ostringstream svg;
    svg.imbue(std::locale::classic());
    svg << std::defaultfloat
        << std::setprecision(std::numeric_limits<double>::max_digits10);

    plot.write(svg, style);

    if (!svg) {
        throw std::ios_base::failure("Failed to generate SVG");
    }

    const std::string content = svg.str();

    if (content.size() >
        static_cast<std::size_t>(
            std::numeric_limits<std::streamsize>::max()
        )) {
        throw std::overflow_error("SVG output is too large");
    }

    std::ofstream output;
    output.exceptions(std::ios::failbit | std::ios::badbit);

    output.open(filename, std::ios::out | std::ios::binary | std::ios::trunc);

    output.write(
        content.data(),
        static_cast<std::streamsize>(content.size())
    );

    output.close();
}

}  // namespace

void PlotSvg(
    const TFunction& function,
    double a,
    double b,
    int pointCount,
    const std::string& filename,
    const PlotOptions& options
) {
    ValidateParameters(a, b, pointCount, filename, options);

    SampleSet samples = CollectSamples(
        function,
        a,
        b,
        pointCount,
        options.discontinuityThreshold
    );

    ExpandConstantRange(samples.minY, samples.maxY);
    ValidateAxisRange(samples.minY, samples.maxY);

    signalsmith::plot::Plot2D plot(options.width, options.height);

    ConfigureAxis(plot.x, a, b, "x");
    ConfigureAxis(plot.y, samples.minY, samples.maxY, "f(x)");

    auto& line = plot.line();
    AddSamplesToLine(line, samples.points);

    WriteSvg(plot, filename);
}
