#pragma once

#include <chrono>
#include <cstddef>
#include <functional>
#include <iosfwd>

#include "life/field.hpp"
#include "life/life_engine.hpp"

namespace visualization {

class Visualizer {
public:
    using DelayFunction =
        std::function<void(std::chrono::milliseconds)>;

    // Создание визуализатора с обычной задержкой
    explicit Visualizer(std::ostream& output);

    // Создание визуализатора с подменяемой задержкой
    Visualizer(std::ostream& output, DelayFunction delay);

    // Отображение начального поля и следующих 100 состояний
    void Run(const life::Field& initial_field) const;

private:
    // Формирование и вывод одного кадра
    void RenderFrame(
        const life::Field& field,
        std::size_t step) const;

    life::LifeEngine engine_;

    // Поток вывода должен существовать дольше визуализатора
    std::ostream& output_;
    DelayFunction delay_;
};

}  // namespace visualization
