#include "factory.hpp"

#include <stdexcept>
#include <utility>
#include <vector>

// Добавляет новый создатель, не заменяя уже зарегистрированные
void FunctionFactory::Register(std::string type, Creator creator) {
    if (type.empty()) {
        throw std::invalid_argument("Function type must not be empty");
    }

    if (!creator) {
        throw std::invalid_argument("Function creator must not be empty");
    }

    const auto result = creators_.try_emplace(
        std::move(type), std::move(creator));

    if (!result.second) {
        throw std::invalid_argument(
            "Function type is already registered: " + result.first->first);
    }
}

// Ищет создатель и передаёт владение новой функцией клиенту
FunctionFactory::FunctionPtr FunctionFactory::Create(
    const std::string& type, const std::any& params) const {

    const auto it = creators_.find(type);

    if (it == creators_.end()) {
        throw std::invalid_argument("Unknown function type: " + type);
    }

    return std::make_unique<const TFunction>(it->second(params));
}

// Передаёт пустой std::any для функции без параметров
FunctionFactory::FunctionPtr FunctionFactory::Create(
    const std::string& type) const {

    return Create(type, std::any{});
}

// Преобразует initializer_list в vector<double>
FunctionFactory::FunctionPtr FunctionFactory::Create(
    const std::string& type,
    std::initializer_list<double> params) const {

    return Create(type, std::any{std::vector<double>(params)});
}
