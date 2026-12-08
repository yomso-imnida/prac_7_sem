#include "factory.hpp"
#include "registration.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <any>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

// Создаёт простую тестовую функцию f(x) = x + shift
TFunction MakeTestFunction(double shift = 0.0) {
    return TFunction(
        [shift](double x) { return x + shift; },
        [](double) { return 1.0; },
        "test");
}

// Регистрирует тестовый создатель без параметров
void RegisterSimple(FunctionFactory& factory, const std::string& name = "test") {
    factory.Register(name, [](const std::any&) { return MakeTestFunction(); });
}

struct LinearParams {
    double slope;
    double intercept;
};

} // namespace

// Проверяет регистрацию и создание функции
TEST(FactoryRegistrationTests, RegisterAndCreate) {
    FunctionFactory factory;
    RegisterSimple(factory);
    const auto f = factory.Create("test");
    EXPECT_DOUBLE_EQ((*f)(3.0), 3.0);
    EXPECT_DOUBLE_EQ(f->GetDeriv(3.0), 1.0);
}

// Проверяет запрет пустого имени
TEST(FactoryRegistrationTests, RegisterEmptyName) {
    FunctionFactory factory;
    EXPECT_THROW(factory.Register("", [](const std::any&) {
        return MakeTestFunction();
    }), std::invalid_argument);
}

// Проверяет запрет пустого создателя
TEST(FactoryRegistrationTests, RegisterEmptyCreator) {
    FunctionFactory factory;
    EXPECT_THROW(factory.Register("test", FunctionFactory::Creator{}),
                 std::invalid_argument);
}

// Проверяет запрет повторной регистрации
TEST(FactoryRegistrationTests, RegisterDuplicateName) {
    FunctionFactory factory;
    RegisterSimple(factory);
    EXPECT_THROW(RegisterSimple(factory), std::invalid_argument);
}

// Проверяет, что повторная регистрация не заменяет старый создатель
TEST(FactoryRegistrationTests, DuplicateRegistrationPreservesCreator) {
    FunctionFactory factory;
    factory.Register("test", [](const std::any&) {
        return MakeTestFunction(2.0);
    });

    EXPECT_THROW(factory.Register("test", [](const std::any&) {
        return MakeTestFunction(10.0);
    }), std::invalid_argument);

    EXPECT_DOUBLE_EQ((*factory.Create("test"))(3.0), 5.0);
}

// Проверяет, что регистрация не вызывает создатель
TEST(FactoryRegistrationTests, RegisterDoesNotInvokeCreator) {
    testing::MockFunction<TFunction(const std::any&)> mock;
    FunctionFactory factory;

    EXPECT_CALL(mock, Call(testing::_)).Times(0);
    factory.Register("test", mock.AsStdFunction());
}

// Проверяет регистрацию лямбда-функции
TEST(FactoryRegistrationTests, RegisterLambdaCreator) {
    FunctionFactory factory;
    factory.Register("shift", [](const std::any& params) {
        return MakeTestFunction(std::any_cast<double>(params));
    });

    EXPECT_DOUBLE_EQ((*factory.Create("shift", 4.0))(2.0), 6.0);
}

// Проверяет регистрацию нескольких разных создателей
TEST(FactoryRegistrationTests, RegisterDifferentNames) {
    FunctionFactory factory;
    factory.Register("first", [](const std::any&) {
        return MakeTestFunction(1.0);
    });
    factory.Register("second", [](const std::any&) {
        return MakeTestFunction(2.0);
    });

    EXPECT_DOUBLE_EQ((*factory.Create("first"))(3.0), 4.0);
    EXPECT_DOUBLE_EQ((*factory.Create("second"))(3.0), 5.0);
}

// Проверяет, что имена различаются по регистру
TEST(FactoryRegistrationTests, NamesAreCaseSensitive) {
    FunctionFactory factory;
    RegisterSimple(factory, "test");

    EXPECT_THROW(factory.Create("Test"), std::invalid_argument);

    RegisterSimple(factory, "Test");
    EXPECT_TRUE(factory.Create("Test") != nullptr);
}

// Проверяет ошибку неизвестного имени функции
TEST(FactoryCreationTests, CreateUnknownFunction) {
    FunctionFactory factory;
    EXPECT_THROW(factory.Create("unknown"), std::invalid_argument);
}

// Проверяет неизвестное пустое имя
TEST(FactoryCreationTests, CreateEmptyName) {
    FunctionFactory factory;
    EXPECT_THROW(factory.Create(""), std::invalid_argument);
}

// Проверяет однократный вызов зарегистрированного создателя
TEST(FactoryCreationTests, CreateInvokesCreatorOnce) {
    testing::MockFunction<TFunction(const std::any&)> mock;
    FunctionFactory factory;
    factory.Register("test", mock.AsStdFunction());

    EXPECT_CALL(mock, Call(testing::Truly([](const std::any& params) {
        return !params.has_value();
    }))).Times(1).WillOnce([](const std::any&) {
        return MakeTestFunction();
    });

    const auto f = factory.Create("test");
    EXPECT_DOUBLE_EQ((*f)(2.0), 2.0);
}

// Проверяет вызов нужного создателя
TEST(FactoryCreationTests, CreateSelectsCorrectCreator) {
    FunctionFactory factory;
    int firstCalls = 0;
    int secondCalls = 0;

    factory.Register("first", [&](const std::any&) {
        ++firstCalls;
        return MakeTestFunction();
    });
    factory.Register("second", [&](const std::any&) {
        ++secondCalls;
        return MakeTestFunction();
    });

    factory.Create("second");

    EXPECT_EQ(firstCalls, 0);
    EXPECT_EQ(secondCalls, 1);
}

// Проверяет отсутствие вызовов посторонних создателей
TEST(FactoryCreationTests, CreateDoesNotInvokeOtherCreators) {
    testing::MockFunction<TFunction(const std::any&)> first;
    testing::MockFunction<TFunction(const std::any&)> second;
    FunctionFactory factory;

    factory.Register("first", first.AsStdFunction());
    factory.Register("second", second.AsStdFunction());

    EXPECT_CALL(first, Call(testing::_)).Times(1)
        .WillOnce([](const std::any&) {
            return MakeTestFunction();
        });
    EXPECT_CALL(second, Call(testing::_)).Times(0);

    EXPECT_TRUE(factory.Create("first") != nullptr);
}

// Проверяет Create у константной фабрики
TEST(FactoryCreationTests, CreateOnConstFactory) {
    const FunctionFactory factory = [] {
        FunctionFactory result;
        RegisterSimple(result);
        return result;
    }();

    EXPECT_DOUBLE_EQ((*factory.Create("test"))(2.0), 2.0);
}

// Проверяет передачу invalid_argument от создателя
TEST(FactoryCreationTests, CreatePropagatesInvalidArgument) {
    FunctionFactory factory;
    factory.Register("fail", [](const std::any&) -> TFunction {
        throw std::invalid_argument("Invalid parameter");
    });

    EXPECT_THROW(factory.Create("fail"), std::invalid_argument);
}

// Проверяет передачу исключений других типов
TEST(FactoryCreationTests, CreatePropagatesOtherException) {
    FunctionFactory factory;
    factory.Register("fail", [](const std::any&) -> TFunction {
        throw std::runtime_error("Creator failed");
    });

    EXPECT_THROW(factory.Create("fail"), std::runtime_error);
}

// Проверяет повторный вызов после ошибки параметров
TEST(FactoryCreationTests, CreateAfterInvalidParameters) {
    FunctionFactory factory;
    factory.Register("number", [](const std::any& params) {
        const auto* number = std::any_cast<double>(&params);
        if (!number) {
            throw std::invalid_argument("Expected double");
        }
        return MakeTestFunction(*number);
    });

    EXPECT_THROW(factory.Create("number", std::any{2}),
                 std::invalid_argument);
    EXPECT_DOUBLE_EQ((*factory.Create("number", 2))(3.0), 5.0);
}

// Проверяет передачу пустого std::any
TEST(FactoryParametersTests, CreateWithoutParameters) {
    FunctionFactory factory;
    bool receivedEmpty = false;

    factory.Register("test", [&](const std::any& params) {
        receivedEmpty = !params.has_value();
        return MakeTestFunction();
    });

    factory.Create("test");
    EXPECT_TRUE(receivedEmpty);
}

// Проверяет преобразование целых чисел в double
TEST(FactoryParametersTests, CreateNormalizesIntegerTypes) {
    FunctionFactory factory;
    std::vector<double> received;

    factory.Register("test", [&](const std::any& params) {
        received.push_back(std::any_cast<double>(params));
        return MakeTestFunction();
    });

    factory.Create("test", short{2});
    factory.Create("test", 3);
    factory.Create("test", 4u);
    factory.Create("test", 5L);
    factory.Create("test", 6LL);
    factory.Create("test", 7ULL);

    EXPECT_EQ(received, (std::vector<double>{2, 3, 4, 5, 6, 7}));
}

// Проверяет преобразование вещественных чисел в double
TEST(FactoryParametersTests, CreateNormalizesFloatingPointTypes) {
    FunctionFactory factory;
    std::vector<double> received;

    factory.Register("test", [&](const std::any& params) {
        received.push_back(std::any_cast<double>(params));
        return MakeTestFunction();
    });

    factory.Create("test", 2.5f);
    factory.Create("test", 3.25);
    factory.Create("test", 4.5L);

    EXPECT_EQ(received, (std::vector<double>{2.5, 3.25, 4.5}));
}

// Проверяет сохранение типа bool
TEST(FactoryParametersTests, CreatePreservesBool) {
    FunctionFactory factory;
    factory.Register("test", [](const std::any& params) {
        EXPECT_EQ(params.type(), typeid(bool));
        EXPECT_TRUE(std::any_cast<bool>(params));
        return MakeTestFunction();
    });

    factory.Create("test", true);
}

// Проверяет сохранение символьных типов
TEST(FactoryParametersTests, CreatePreservesCharacterTypes) {
    FunctionFactory factory;
    std::vector<std::string> receivedTypes;

    factory.Register("test", [&](const std::any& params) {
        receivedTypes.emplace_back(params.type().name());
        return MakeTestFunction();
    });

    factory.Create("test", 'A');
    factory.Create("test", static_cast<signed char>(65));
    factory.Create("test", static_cast<unsigned char>(65));
    factory.Create("test", wchar_t{65});
    factory.Create("test", char16_t{65});
    factory.Create("test", char32_t{65});

    EXPECT_EQ(receivedTypes, (std::vector<std::string>{
        typeid(char).name(),
        typeid(signed char).name(),
        typeid(unsigned char).name(),
        typeid(wchar_t).name(),
        typeid(char16_t).name(),
        typeid(char32_t).name()
    }));
}

// Проверяет передачу строк без изменения типа
TEST(FactoryParametersTests, CreatePreservesStringTypes) {
    FunctionFactory factory;
    factory.Register("test", [](const std::any& params) {
        if (params.type() == typeid(const char*)) {
            EXPECT_EQ(
                std::string(std::any_cast<const char*>(params)), "abc");
        } else {
            EXPECT_EQ(params.type(), typeid(std::string));
            EXPECT_EQ(std::any_cast<std::string>(params), "abc");
        }
        return MakeTestFunction();
    });

    factory.Create("test", "abc");
    factory.Create("test", std::string("abc"));
}

// Проверяет преобразование списка коэффициентов в vector<double>
TEST(FactoryParametersTests, CreateWithInitializerList) {
    FunctionFactory factory;
    factory.Register("test", [](const std::any& params) {
        EXPECT_EQ(std::any_cast<std::vector<double>>(params),
                  (std::vector<double>{7.0, 0.0, 3.0, 15.0}));
        return MakeTestFunction();
    });

    factory.Create("test", {7, 0, 3, 15});
}

// Проверяет передачу пустого списка как пустого вектора
TEST(FactoryParametersTests, CreateWithEmptyInitializerList) {
    FunctionFactory factory;
    factory.Register("test", [](const std::any& params) {
        EXPECT_TRUE(std::any_cast<std::vector<double>>(params).empty());
        return MakeTestFunction();
    });

    factory.Create("test", {});
}

// Проверяет передачу готового вектора коэффициентов
TEST(FactoryParametersTests, CreateWithVector) {
    FunctionFactory factory;
    factory.Register("test", [](const std::any& params) {
        EXPECT_EQ(std::any_cast<std::vector<double>>(params),
                  (std::vector<double>{1.0, 2.0}));
        return MakeTestFunction();
    });

    factory.Create("test", std::vector<double>{1.0, 2.0});
}

// Проверяет передачу пользовательской структуры через std::any
TEST(FactoryParametersTests, CreatePreservesCustomType) {
    FunctionFactory factory;
    factory.Register("linear", [](const std::any& params) {
        const LinearParams p = std::any_cast<LinearParams>(params);
        return TFunction(
            [p](double x) { return p.slope * x + p.intercept; },
            [p](double) { return p.slope; },
            "linear");
    });

    const auto f = factory.Create("linear", LinearParams{2.0, 3.0});
    EXPECT_DOUBLE_EQ((*f)(4.0), 11.0);
    EXPECT_DOUBLE_EQ(f->GetDeriv(4.0), 2.0);
}

// Проверяет сохранение типа явно упакованного std::any
TEST(FactoryParametersTests, CreatePreservesExplicitAny) {
    FunctionFactory factory;
    factory.Register("test", [](const std::any& params) {
        EXPECT_EQ(params.type(), typeid(int));
        EXPECT_EQ(std::any_cast<int>(params), 2);
        return MakeTestFunction();
    });

    factory.Create("test", std::any{2});
}

// Проверяет явно переданный пустой std::any
TEST(FactoryParametersTests, CreateWithEmptyAny) {
    FunctionFactory factory;
    factory.Register("test", [](const std::any& params) {
        EXPECT_TRUE(!params.has_value());
        return MakeTestFunction();
    });

    factory.Create("test", std::any{});
}

// Проверяет запрет long double вне диапазона double
TEST(FactoryParametersTests, CreateRejectsOutOfRangeLongDouble) {
    if (std::numeric_limits<long double>::max_exponent >
        std::numeric_limits<double>::max_exponent) {

        FunctionFactory factory;
        RegisterSimple(factory);

        EXPECT_THROW(
            factory.Create("test", std::numeric_limits<long double>::max()),
            std::invalid_argument);
    }
}

// Проверяет возвращаемый тип unique_ptr<const TFunction>
TEST(FactoryOwnershipTests, CreateReturnsUniquePtr) {
    static_assert(std::is_same_v<
        decltype(std::declval<const FunctionFactory&>().Create("test")),
        std::unique_ptr<const TFunction>>);

    EXPECT_TRUE(true);
}

// Проверяет непустой указатель после создания
TEST(FactoryOwnershipTests, CreateReturnsNonNull) {
    FunctionFactory factory;
    RegisterSimple(factory);
    EXPECT_TRUE(factory.Create("test") != nullptr);
}

// Проверяет, что каждый Create создаёт отдельный объект
TEST(FactoryOwnershipTests, CreateReturnsIndependentObjects) {
    FunctionFactory factory;
    RegisterSimple(factory);

    const auto first = factory.Create("test");
    const auto second = factory.Create("test");

    EXPECT_TRUE(first.get() != second.get());
}

// Проверяет работу функции после уничтожения фабрики
TEST(FactoryOwnershipTests, FunctionSurvivesFactoryDestruction) {
    FunctionFactory::FunctionPtr function;

    {
        FunctionFactory factory;
        RegisterSimple(factory);
        function = factory.Create("test");
    }

    EXPECT_DOUBLE_EQ((*function)(3.0), 3.0);
    EXPECT_DOUBLE_EQ(function->GetDeriv(3.0), 1.0);
    EXPECT_EQ(function->ToString(), "test");
}

// Проверяет передачу владения указателем при перемещении
TEST(FactoryOwnershipTests, FunctionPtrMove) {
    FunctionFactory factory;
    RegisterSimple(factory);

    auto original = factory.Create("test");
    auto moved = std::move(original);

    EXPECT_TRUE(original == nullptr);
    EXPECT_DOUBLE_EQ((*moved)(3.0), 3.0);
}

// Проверяет независимость реестров копий фабрики
TEST(FactoryOwnershipTests, CopiedFactoriesHaveIndependentRegistries) {
    FunctionFactory original;
    RegisterSimple(original);

    FunctionFactory copy = original;
    RegisterSimple(copy, "another");

    EXPECT_TRUE(copy.Create("another") != nullptr);
    EXPECT_THROW(original.Create("another"), std::invalid_argument);
    EXPECT_TRUE(original.Create("test") != nullptr);
}

// Проверяет тождественную функцию в стандартной фабрике
TEST(DefaultFactoryTests, DefaultFactoryIdent) {
    const auto factory = CreateDefaultFactory();
    const auto f = factory.Create("ident");

    EXPECT_DOUBLE_EQ((*f)(3.0), 3.0);
    EXPECT_DOUBLE_EQ(f->GetDeriv(3.0), 1.0);
    EXPECT_EQ(f->ToString(), "x");
}

// Проверяет константу в стандартной фабрике
TEST(DefaultFactoryTests, DefaultFactoryConstant) {
    const auto factory = CreateDefaultFactory();
    const auto f = factory.Create("const", 5);

    EXPECT_DOUBLE_EQ((*f)(3.0), 5.0);
    EXPECT_DOUBLE_EQ(f->GetDeriv(3.0), 0.0);
    EXPECT_EQ(f->ToString(), "5");
}

// Проверяет степенную функцию в стандартной фабрике
TEST(DefaultFactoryTests, DefaultFactoryPower) {
    const auto factory = CreateDefaultFactory();
    const auto f = factory.Create("power", 2);

    EXPECT_DOUBLE_EQ((*f)(3.0), 9.0);
    EXPECT_DOUBLE_EQ(f->GetDeriv(3.0), 6.0);
    EXPECT_EQ(f->ToString(), "x^2");
}

// Проверяет экспоненту в стандартной фабрике
TEST(DefaultFactoryTests, DefaultFactoryExp) {
    const auto factory = CreateDefaultFactory();
    const auto f = factory.Create("exp");

    EXPECT_DOUBLE_EQ((*f)(0.0), 1.0);
    EXPECT_DOUBLE_EQ(f->GetDeriv(0.0), 1.0);
    EXPECT_EQ(f->ToString(), "exp(x)");
}

// Проверяет полином в стандартной фабрике
TEST(DefaultFactoryTests, DefaultFactoryPolynomial) {
    const auto factory = CreateDefaultFactory();
    const auto f = factory.Create("polynomial", {7, 0, 3, 15});

    EXPECT_DOUBLE_EQ((*f)(1.0), 25.0);
    EXPECT_DOUBLE_EQ(f->GetDeriv(1.0), 51.0);
    EXPECT_EQ(f->ToString(), "7 + 3*x^2 + 15*x^3");
}

// Проверяет, что обычная фабрика не содержит встроенных функций
TEST(DefaultFactoryTests, EmptyFactoryHasNoBuiltInFunctions) {
    FunctionFactory factory;

    EXPECT_THROW(factory.Create("ident"), std::invalid_argument);
    EXPECT_THROW(factory.Create("power", 2), std::invalid_argument);
}

// Проверяет возможность расширения стандартной фабрики
TEST(DefaultFactoryTests, DefaultFactoryCanBeExtended) {
    auto factory = CreateDefaultFactory();
    RegisterSimple(factory, "custom");

    EXPECT_DOUBLE_EQ((*factory.Create("custom"))(2.0), 2.0);
    EXPECT_TRUE(factory.Create("ident") != nullptr);
}

// Проверяет независимость двух стандартных фабрик
TEST(DefaultFactoryTests, DefaultFactoriesAreIndependent) {
    auto first = CreateDefaultFactory();
    auto second = CreateDefaultFactory();

    RegisterSimple(first, "custom");

    EXPECT_TRUE(first.Create("custom") != nullptr);
    EXPECT_THROW(second.Create("custom"), std::invalid_argument);
}

// Проверяет запрет повторной регистрации встроенной функции
TEST(DefaultFactoryTests, DefaultFactoryRejectsDuplicateRegistration) {
    auto factory = CreateDefaultFactory();

    EXPECT_THROW(RegisterSimple(factory, "power"), std::invalid_argument);
    EXPECT_DOUBLE_EQ((*factory.Create("power", 2))(3.0), 9.0);
}

// Проверяет передачу ошибок параметров встроенным создателям
TEST(DefaultFactoryTests, DefaultFactoryRejectsInvalidParameters) {
    const auto factory = CreateDefaultFactory();

    EXPECT_THROW(factory.Create("ident", 5), std::invalid_argument);
    EXPECT_THROW(factory.Create("exp", true), std::invalid_argument);
    EXPECT_THROW(factory.Create("const"), std::invalid_argument);
    EXPECT_THROW(factory.Create("const", true), std::invalid_argument);
    EXPECT_THROW(factory.Create("power", "abc"), std::invalid_argument);
    EXPECT_THROW(factory.Create("power", 'A'), std::invalid_argument);
    EXPECT_THROW(factory.Create("power", std::any{2}), std::invalid_argument);
    EXPECT_THROW(factory.Create("polynomial", 2), std::invalid_argument);
    EXPECT_THROW(factory.Create("polynomial", {}), std::invalid_argument);
    EXPECT_THROW(factory.Create("polynomial"), std::invalid_argument);
}

// Проверяет создание полинома из готового вектора
TEST(DefaultFactoryTests, DefaultFactoryPolynomialVector) {
    const auto factory = CreateDefaultFactory();
    const std::vector<double> coefficients{1.0, 2.0, 3.0};
    const auto f = factory.Create("polynomial", coefficients);

    EXPECT_DOUBLE_EQ((*f)(2.0), 17.0);
    EXPECT_DOUBLE_EQ(f->GetDeriv(2.0), 14.0);
}
