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

# Движок клеточного автомата
add_library(life_core STATIC
    src/life/life_engine.cpp
)

target_include_directories(life_core PUBLIC include)
enable_project_warnings(life_core)

# Генетический алгоритм
add_library(ga_core STATIC
    src/ga/life_fitness.cpp
    src/ga/proportional_selection.cpp
    src/ga/two_point_crossover.cpp
    src/ga/bit_flip_mutation.cpp
    src/ga/genetic_algorithm.cpp
)

target_link_libraries(ga_core PUBLIC life_core)
enable_project_warnings(ga_core)

# Чтение и сохранение конфигураций поля
add_library(field_io STATIC
    src/io/field_io.cpp
)

target_include_directories(field_io PUBLIC include)
enable_project_warnings(field_io)

# Исполняемый файл для одного запуска генетического алгоритма
add_executable(ga_solver
    src/main.cpp
)

target_link_libraries(ga_solver PRIVATE
    ga_core
    life_core
    field_io
)

enable_project_warnings(ga_solver)

# Подключение поддержки стандартных потоков
find_package(Threads REQUIRED)

# Библиотека консольной визуализации
add_library(visualization_core STATIC
    src/visualization/visualizer.cpp
)

target_include_directories(visualization_core PUBLIC include)

target_link_libraries(visualization_core
    PUBLIC
        life_core
    PRIVATE
        field_io
        Threads::Threads
)

enable_project_warnings(visualization_core)

# Исполняемый файл консольного визуализатора
add_executable(life_visualizer
    src/visualization/main.cpp
)

target_link_libraries(life_visualizer PRIVATE
    visualization_core
    field_io
)

enable_project_warnings(life_visualizer)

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

    add_executable(ga_tests
        tests/life_engine_tests.cpp
        tests/fitness_tests.cpp
        tests/selection_tests.cpp
        tests/crossover_tests.cpp
        tests/mutation_tests.cpp
        tests/genetic_algorithm_tests.cpp
        tests/field_io_tests.cpp
        tests/visualizer_tests.cpp
    )

    target_link_libraries(ga_tests PRIVATE
        life_core
        ga_core
        field_io
        visualization_core
        GTest::gmock_main
    )

    enable_project_warnings(ga_tests)

    gtest_discover_tests(ga_tests)

    # Проверка параметров командной строки генетического алгоритма
    add_test(
        NAME CommandLineTest
        COMMAND ${CMAKE_COMMAND}
            "-DSOLVER=$<TARGET_FILE:ga_solver>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_tests.cmake"
    )

    # Проверка параметров командной строки визуализатора
    add_test(
        NAME VisualizerCommandLineTest
        COMMAND ${CMAKE_COMMAND}
            "-DVISUALIZER=$<TARGET_FILE:life_visualizer>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/visualizer_cli_tests.cmake"
    )

    set_tests_properties(VisualizerCommandLineTest PROPERTIES
        TIMEOUT 10
    )
endif()
