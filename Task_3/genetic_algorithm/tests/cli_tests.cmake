# Проверка наличия исполняемого файла
if(NOT DEFINED SOLVER OR NOT EXISTS "${SOLVER}")
    message(FATAL_ERROR "ga_solver executable not found")
endif()

# Создание отдельного каталога для тестирования
string(RANDOM LENGTH 16 ALPHABET "0123456789abcdef" test_id)

set(test_dir "${CMAKE_CURRENT_BINARY_DIR}/ga_cli_test_${test_id}")

if(EXISTS "${test_dir}")
    message(FATAL_ERROR "Test directory already exists")
endif()

file(MAKE_DIRECTORY "${test_dir}")

# Проверка запуска программы с заданными аргументами
function(CheckInvocation expected_code)
    execute_process(
        COMMAND "${SOLVER}" ${ARGN}
        WORKING_DIRECTORY "${test_dir}"
        RESULT_VARIABLE actual_code
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error
        TIMEOUT 15
    )

    if(NOT "${actual_code}" STREQUAL "${expected_code}")
        message(FATAL_ERROR
            "Arguments: ${ARGN}\n"
            "Expected exit code: ${expected_code}\n"
            "Actual exit code: ${actual_code}\n"
            "Output: ${output}\n"
            "Error: ${error}"
        )
    endif()

    # Проверка вывода справки
    if("${expected_code}" STREQUAL "0")
        if(NOT output MATCHES "Usage:" OR NOT error STREQUAL "")
            message(FATAL_ERROR "Invalid help output")
        endif()
    else()
        # При ошибке stdout должен оставаться пустым
        if(NOT output STREQUAL "" OR error STREQUAL "")
            message(FATAL_ERROR
                "Invalid error output for arguments: ${ARGN}")
        endif()
    endif()

    # Ни один из проверяемых запусков не должен создавать файлы
    file(GLOB artifacts "${test_dir}/*")

    if(artifacts)
        message(FATAL_ERROR
            "Unexpected files or directories: ${artifacts}")
    endif()
endfunction()

# Вывод справки
CheckInvocation(0 --help)

# Отсутствие обязательных параметров
CheckInvocation(2)
CheckInvocation(2 --run 1 --seed 42)
CheckInvocation(2 --series 0 --seed 42)
CheckInvocation(2 --series 0 --run 1)

# Недопустимые номера серий
CheckInvocation(2 --series -1 --run 1 --seed 42)
CheckInvocation(2 --series 10 --run 1 --seed 42)

# Недопустимые номера прогонов
CheckInvocation(2 --series 0 --run 0 --seed 42)
CheckInvocation(2 --series 0 --run 11 --seed 42)

# Некорректные seed
CheckInvocation(2 --series 0 --run 1 --seed -1)
CheckInvocation(2 --series 0 --run 1 --seed 4294967296)
CheckInvocation(2 --series 0 --run 1 --seed 99999999999999999999)

# Некорректные числовые значения
CheckInvocation(2 --series 0.5 --run 1 --seed 42)
CheckInvocation(2 --series 0abc --run 1 --seed 42)
CheckInvocation(2 --series 0 --run 1 --seed 42abc)

# Отсутствие значения параметра
CheckInvocation(2 --series 0 --run 1 --seed)
CheckInvocation(2 --series --run 1 --seed 42)
CheckInvocation(2 --series 0 --run 1 --seed 42 --output-dir)

# Неизвестные параметры
CheckInvocation(2 --series 0 --run 1 --seed 42 --unknown 1)

# Повторное указание параметров
CheckInvocation(2 --series 0 --run 1 --seed 42 --series 1)
CheckInvocation(2 --series 0 --run 1 --seed 42 --run 2)
CheckInvocation(2 --series 0 --run 1 --seed 42 --seed 43)
CheckInvocation(2 --series 0 --run 1 --seed 42
                --output-dir output --output-dir another)

# Использование справки вместе с другими параметрами
CheckInvocation(2 --series 0 --run 1 --seed 42 --help)

# Проверка отсутствия выходного каталога при ошибке аргументов
CheckInvocation(2 --series 10 --run 1 --seed 42 --output-dir output)

# Удаление временного каталога после успешного тестирования
file(REMOVE_RECURSE "${test_dir}")

message(STATUS "All command line checks passed")
