#include "visualization/visualizer.hpp"

#include <ostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>

#include "io/field_io.hpp"

namespace {

// Параметры моделирования и обновления экрана
constexpr std::size_t kSteps = 100;
constexpr std::size_t kStepWidth = 3;
constexpr std::chrono::milliseconds kFrameDelay{500};

constexpr char kClearScreen[] = "\x1b[2J";
constexpr char kCursorHome[] = "\x1b[H";

}  // namespace

namespace visualization {

// В обычном режиме используется реальная задержка
Visualizer::Visualizer(std::ostream& output)
    : Visualizer(output, [](std::chrono::milliseconds duration) {
          std::this_thread::sleep_for(duration);
      }) {}

// Сохранение и проверка функции задержки
Visualizer::Visualizer(
    std::ostream& output,
    DelayFunction delay)
    : output_(output), delay_(std::move(delay)) {
    if (!delay_) {
        throw std::invalid_argument(
            "Delay function must not be empty");
    }
}

// Отображение начального и всех последующих состояний
void Visualizer::Run(const life::Field& initial_field) const {
    life::Field field = initial_field;

    RenderFrame(field, 0);

    for (std::size_t step = 1; step <= kSteps; ++step) {
        delay_(kFrameDelay);
        field = engine_.Step(field);
        RenderFrame(field, step);
    }
}

// Формирование кадра без лишнего перевода строки
void Visualizer::RenderFrame(
    const life::Field& field,
    std::size_t step) const {
    std::string frame;

    // Очистка экрана только перед начальным состоянием
    if (step == 0) {
        frame += kClearScreen;
    }

    frame += kCursorHome;

    // Номер шага фиксированной ширины
    std::string number = std::to_string(step);
    number.insert(0, kStepWidth - number.size(), '0');

    frame += "Step: " + number + "/" +
             std::to_string(kSteps) + "\n";
    frame += io::FormatField(field);

    // Перемещение курсора под заголовок и матрицу поля
    frame += "\x1b[" +
             std::to_string(life::kFieldHeight + 2) + ";1H";

    // Немедленный вывод кадра и проверка ошибок потока
    output_.write(
        frame.data(),
        static_cast<std::streamsize>(frame.size()));

    output_.flush();

    if (!output_) {
        throw std::runtime_error(
            "Failed to write visualization frame");
    }
}

}  // namespace visualization
