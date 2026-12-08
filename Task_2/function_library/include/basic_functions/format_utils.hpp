#pragma once

#include <charconv>
#include <stdexcept>
#include <string>
#include <system_error>

namespace detail {

// Преобразует double в короткую строку без зависимости от локали
inline std::string FormatDouble(double value) {
    if (value == 0.0) {
        return "0"; // Одинаково записываем +0.0 и -0.0
    }

    char buffer[128];
    const auto result = std::to_chars(
        buffer, buffer + sizeof(buffer), value, std::chars_format::general);
    if (result.ec != std::errc{}) {
        throw std::runtime_error("Failed to format double");
    }
    return std::string(buffer, result.ptr);
}

} // namespace detail
