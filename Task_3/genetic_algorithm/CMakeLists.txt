cmake_minimum_required(VERSION 3.23)

project(genetic_algorithm LANGUAGES CXX)

# Настройки стандарта C++
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Предупреждения компилятора
function(enable_project_warnings target)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()
endfunction()

# Подключение тестирования
include(CTest)

if(BUILD_TESTING)
    find_package(GTest REQUIRED)

    if(NOT TARGET GTest::gmock_main)
        message(FATAL_ERROR
            "Google Mock is required. Install libgmock-dev."
        )
    endif()

    include(GoogleTest)

    message(STATUS "Google Test and Google Mock are available")
endif()
