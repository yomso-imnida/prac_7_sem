#pragma once

#include <filesystem>
#include <string>

#include "life/field.hpp"

namespace io {

// Сохранение конфигурации поля в текстовый файл
void SaveField(const life::Field& field,
               const std::filesystem::path& path);

// Загрузка конфигурации поля из текстового файла
[[nodiscard]] life::Field LoadField(
    const std::filesystem::path& path);

// Преобразование поля в текстовую матрицу
[[nodiscard]] std::string FormatField(const life::Field& field);

}  // namespace io