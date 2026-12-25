#include "io/field_io.hpp"

#include <cstddef>
#include <fstream>
#include <stdexcept>

namespace {

// Символы пустой и живой клеток
constexpr char kDeadCell = '-';
constexpr char kAliveCell[] = "\xD0\xA5";
constexpr std::size_t kAliveCellBytes = 2;

// Формирование сообщения об ошибке с указанием пути к файлу
std::runtime_error FileError(
    const std::filesystem::path& path,
    const std::string& message) {
    return std::runtime_error(path.string() + ": " + message);
}

// Разбор одной строки текстовой матрицы
void ParseRow(const std::string& line,
              std::size_t row,
              life::Field& field,
              const std::filesystem::path& path) {
    // Позиция байта и номер клетки в строке
    std::size_t position = 0;
    std::size_t col = 0;

    const std::string location = "Row " + std::to_string(row + 1);

    while (position < line.size()) {
        // Проверка выхода за границы поля
        if (col >= life::kFieldWidth) {
            throw FileError(path, location + ": too many cells");
        }

        bool alive = false;

        // Распознавание символов клеток с учётом UTF-8
        if (line[position] == kDeadCell) {
            ++position;
        } else if (line.compare(position, kAliveCellBytes,
                                kAliveCell) == 0) {
            alive = true;
            position += kAliveCellBytes;
        } else {
            throw FileError(
                path,
                location + ", cell " + std::to_string(col + 1) +
                    ": invalid cell symbol");
        }

        // Запись состояния клетки в поле
        field[life::CellIndex(row, col)] = alive;
        ++col;
    }

    // Проверка количества клеток в строке
    if (col != life::kFieldWidth) {
        throw FileError(path, location + ": too few cells");
    }
}

}  // namespace

namespace io {

// Формирование текстовой матрицы без завершающего перевода строки
std::string FormatField(const life::Field& field) {
    std::string result;

    // Резервирование памяти с учётом максимального размера UTF-8
    result.reserve(
        life::kFieldSize * kAliveCellBytes + life::kFieldHeight - 1);

    // Обход поля по строкам и столбцам
    for (std::size_t row = 0; row < life::kFieldHeight; ++row) {
        if (row != 0) {
            result += '\n';
        }

        for (std::size_t col = 0; col < life::kFieldWidth; ++col) {
            if (field[life::CellIndex(row, col)]) {
                result += kAliveCell;
            } else {
                result += kDeadCell;
            }
        }
    }

    return result;
}

// Сохранение поля в текстовый файл
void SaveField(const life::Field& field,
               const std::filesystem::path& path) {
    const auto text = FormatField(field);

    // Открытие файла в бинарном режиме с перезаписью содержимого
    std::ofstream output(
        path, std::ios::binary | std::ios::trunc);

    if (!output) {
        throw FileError(path, "failed to open file for writing");
    }

    // Запись матрицы с завершающим переводом строки
    output << text << '\n';

    if (!output) {
        throw FileError(path, "failed to write field");
    }

    // Проверка ошибок, возникающих при закрытии файла
    output.close();

    if (!output) {
        throw FileError(path, "failed to close output file");
    }
}

// Загрузка и проверка текстовой матрицы
life::Field LoadField(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);

    if (!input) {
        throw FileError(path, "failed to open file for reading");
    }

    life::Field field;
    std::string line;

    // Чтение ровно заданного количества строк
    for (std::size_t row = 0; row < life::kFieldHeight; ++row) {
        if (!std::getline(input, line)) {
            if (input.bad() || !input.eof()) {
                throw FileError(path, "failed to read field");
            }

            throw FileError(
                path, "missing row " + std::to_string(row + 1));
        }

        // Удаление CR при чтении файлов с CRLF
        if (!input.eof() && !line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        ParseRow(line, row, field, path);
    }

    // Проверка отсутствия дополнительных строк
    if (std::getline(input, line)) {
        throw FileError(path, "too many rows");
    }

    // Проверка ошибок чтения
    if (input.bad() || !input.eof()) {
        throw FileError(path, "failed to read field");
    }

    return field;
}

}  // namespace io
