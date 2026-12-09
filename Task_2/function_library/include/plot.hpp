#pragma once

#include <string>

#include "function.hpp"

// Параметры оформления и обработки разрывов графика
struct PlotOptions {
    double discontinuityThreshold = 1e6;
    double width = 800.0;
    double height = 500.0;
};

// Строит график функции на [a, b] и сохраняет его в SVG
void PlotSvg(
    const TFunction& function,
    double a,
    double b,
    int pointCount,
    const std::string& filename,
    const PlotOptions& options = PlotOptions{}
);
