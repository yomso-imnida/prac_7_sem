cmake_minimum_required(VERSION 3.20)

project(function_library LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Библиотека математических функций
add_library(function_library STATIC
    src/function.cpp
    src/factory.cpp
    src/registration.cpp
    src/operators.cpp
    src/root_finder.cpp
    src/plot.cpp
)

# Подключение Signalsmith Plot
target_include_directories(function_library SYSTEM PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/signalsmith_plot"
)

target_include_directories(function_library
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Пример использования библиотеки
add_executable(function_library_example
    examples/main.cpp
)

target_link_libraries(function_library_example
    PRIVATE function_library
)

# Тестирование
include(CTest)

if(BUILD_TESTING)
    include(FetchContent)

    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.18.0
        GIT_SHALLOW TRUE
    )

    FetchContent_MakeAvailable(googletest)

    add_executable(function_library_tests
        tests/function_tests.cpp
        tests/basic_functions_tests.cpp
        tests/factory_tests.cpp
        tests/operators_tests.cpp
        tests/operator_compatibility_tests.cpp
        tests/derivative_tests.cpp
        tests/root_finder_tests.cpp
        tests/plot_tests.cpp
    )

    target_link_libraries(function_library_tests
        PRIVATE
            function_library
            GTest::gtest_main
            GTest::gmock
    )

    include(GoogleTest)
    gtest_discover_tests(function_library_tests)
endif()
