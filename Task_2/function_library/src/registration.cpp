#include "registration.hpp"

#include "basic_functions/constant.hpp"
#include "basic_functions/exp.hpp"
#include "basic_functions/ident.hpp"
#include "basic_functions/polynomial.hpp"
#include "basic_functions/power.hpp"

// Регистрирует пять основных функций в новой фабрике
FunctionFactory CreateDefaultFactory() {
    FunctionFactory factory;

    factory.Register("ident", CreateIdent);
    factory.Register("const", CreateConstant);
    factory.Register("power", CreatePower);
    factory.Register("exp", CreateExp);
    factory.Register("polynomial", CreatePolynomial);

    return factory;
}
