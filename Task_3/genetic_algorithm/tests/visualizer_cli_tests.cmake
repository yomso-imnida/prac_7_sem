# Проверка наличия пути к исполняемому файлу
if(NOT DEFINED VISUALIZER OR NOT EXISTS "${VISUALIZER}")
    message(FATAL_ERROR "life_visualizer is not available")
endif()

# Проверка кода завершения и содержимого потоков вывода
function(CheckInvocation expected_code expected_stdout expected_stderr)
    execute_process(
        COMMAND "${VISUALIZER}" ${ARGN}
        RESULT_VARIABLE actual_code
        OUTPUT_VARIABLE actual_stdout
        ERROR_VARIABLE actual_stderr
    )

    if(NOT "${actual_code}" STREQUAL "${expected_code}")
        message(FATAL_ERROR
            "Expected code ${expected_code}, got ${actual_code}: ${ARGN}"
        )
    endif()

    if("${expected_stdout}" STREQUAL "")
        if(NOT "${actual_stdout}" STREQUAL "")
            message(FATAL_ERROR
                "Unexpected stdout: ${actual_stdout}"
            )
        endif()
    else()
        string(FIND "${actual_stdout}" "${expected_stdout}" position)

        if(position EQUAL -1)
            message(FATAL_ERROR
                "Unexpected stdout: ${actual_stdout}"
            )
        endif()
    endif()

    if("${expected_stderr}" STREQUAL "")
        if(NOT "${actual_stderr}" STREQUAL "")
            message(FATAL_ERROR
                "Unexpected stderr: ${actual_stderr}"
            )
        endif()
    else()
        string(FIND "${actual_stderr}" "${expected_stderr}" position)

        if(position EQUAL -1)
            message(FATAL_ERROR
                "Unexpected stderr: ${actual_stderr}"
            )
        endif()
    endif()
endfunction()

# Подготовка временных файлов
string(RANDOM LENGTH 12 ALPHABET "0123456789abcdef" suffix)
set(test_dir "${CMAKE_CURRENT_BINARY_DIR}/visualizer_cli_${suffix}")

file(MAKE_DIRECTORY "${test_dir}")

set(invalid_path "${test_dir}/invalid field.txt")
file(WRITE "${invalid_path}" "invalid\n")

set(valid_path "${test_dir}/valid field.txt")
string(REPEAT "-" 50 row)
string(REPEAT "${row}\n" 50 matrix)

file(WRITE "${valid_path}" "${matrix}")

# Проверка справки и некорректных аргументов
CheckInvocation(0 "Usage: life_visualizer" "" --help)
CheckInvocation(2 "" "Usage:")
CheckInvocation(2 "" "Usage:" --unknown)
CheckInvocation(2 "" "Usage:" --help extra)
CheckInvocation(2 "" "Usage:" "${valid_path}" extra)

# Пустой аргумент передаётся явно без разворачивания списка
execute_process(
    COMMAND "${VISUALIZER}" ""
    RESULT_VARIABLE empty_code
    OUTPUT_VARIABLE empty_stdout
    ERROR_VARIABLE empty_stderr
)

if(NOT "${empty_code}" STREQUAL "2"
   OR NOT "${empty_stdout}" STREQUAL ""
   OR NOT "${empty_stderr}" MATCHES "Usage:")
    message(FATAL_ERROR "Empty argument was not rejected")
endif()

# Проверка ошибок загрузки и отсутствия терминала
CheckInvocation(1 "" "failed to open file for reading"
    "${test_dir}/missing.txt")

CheckInvocation(1 "" "invalid cell symbol"
    "${invalid_path}")

CheckInvocation(1 "" "requires a terminal"
    "${valid_path}")

# Удаление временных файлов после успешных проверок
file(REMOVE_RECURSE "${test_dir}")
