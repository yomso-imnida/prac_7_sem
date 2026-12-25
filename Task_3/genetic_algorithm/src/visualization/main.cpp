#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

#include <sys/ioctl.h>
#include <unistd.h>

#include "io/field_io.hpp"
#include "life/field.hpp"
#include "visualization/visualizer.hpp"

namespace {

// Минимальный размер терминала с учётом номера шага и курсора
constexpr std::size_t kMinColumns = life::kFieldWidth + 1;
constexpr std::size_t kMinRows = life::kFieldHeight + 2;

// Вывод справки по использованию визуализатора
void PrintUsage(std::ostream& output) {
    output << "Usage: life_visualizer <field-file>\n"
           << "       life_visualizer --help\n"
           << "Requires an ANSI-compatible terminal with at least "
           << kMinColumns << " columns and "
           << kMinRows << " rows\n";
}

// Проверка возможности отображения в терминале Linux
void CheckTerminal() {
    if (::isatty(STDOUT_FILENO) == 0) {
        throw std::runtime_error(
            "Visualization requires a terminal");
    }

    struct winsize size {};

    if (::ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == -1) {
        throw std::runtime_error(
            "Failed to determine terminal size");
    }

    if (size.ws_col < kMinColumns || size.ws_row < kMinRows) {
        throw std::runtime_error(
            "Terminal is too small: requires at least " +
            std::to_string(kMinColumns) + " columns and " +
            std::to_string(kMinRows) + " rows");
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    // Обработка отдельного запроса справки
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        PrintUsage(std::cout);
        return 0;
    }

    // Проверка единственного позиционного аргумента
    if (argc != 2 || argv[1][0] == '\0' || argv[1][0] == '-') {
        std::cerr
            << "Error: Expected exactly one field-file argument\n";

        PrintUsage(std::cerr);
        return 2;
    }

    try {
        // Полная загрузка поля до начала отображения
        const std::filesystem::path path(argv[1]);
        const life::Field field = io::LoadField(path);

        CheckTerminal();

        visualization::Visualizer visualizer(std::cout);
        visualizer.Run(field);

        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
