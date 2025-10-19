#!/bin/bash

# ==============================================================================
# run_all_tests.sh (Cross-Platform Version)
#
# Скрипт для автоматизированного запуска тестов производительности
# для OpenMP/MPI программ. Работает на Linux (GNU time) и macOS (BSD time).
#
# Использование:
# ./run_all_tests.sh --binary-path <путь_к_бинарнику> --data-dir <путь_к_данным>
# ==============================================================================

# --- Конфигурация Тестов ---
THREADS=(1 2 4 8 12 14 16 28 32) # Для M2 можно использовать (1 2 4 8 10)

# --- Функции ---
print_usage() {
    echo "Usage: $0 --binary-path <path_to_executable> --data-dir <path_to_data_directory>"
    echo "  --binary-path: Путь к скомпилированному исполняемому файлу."
    echo "  --data-dir:    Путь к директории с входными .txt файлами."
}

# --- Парсинг и Валидация Аргументов ---
# (Этот блок остается без изменений)
BINARY_PATH=""
DATA_DIR=""
while [[ $# -gt 0 ]]; do
    key="$1"
    case $key in
        --binary-path) BINARY_PATH="$2"; shift; shift;;
        --data-dir) DATA_DIR="$2"; shift; shift;;
        *) echo "Error: Unknown argument $1" >&2; print_usage >&2; exit 1;;
    esac
done
if [ -z "$BINARY_PATH" ] || [ -z "$DATA_DIR" ]; then
    echo "Error: Missing required arguments." >&2; print_usage >&2; exit 1
fi
if [ ! -f "$BINARY_PATH" ]; then
    echo "Error: Binary file not found at '$BINARY_PATH'" >&2; exit 1
fi
if [ ! -x "$BINARY_PATH" ]; then
    echo "Error: Binary file at '$BINARY_PATH' is not executable. Use 'chmod +x $BINARY_PATH'" >&2; exit 1
fi
if [ ! -d "$DATA_DIR" ]; then
    echo "Error: Data directory not found at '$DATA_DIR'" >&2; exit 1
fi

# --- Определение типа `time` ---
# Проверяем, поддерживает ли /usr/bin/time флаг -f. Если да - это GNU time.
# Если нет - это BSD time.
TIME_CMD=""
if /usr/bin/time -f "%e" sleep 0.01 >/dev/null 2>&1; then
    # GNU time
    TIME_CMD="/usr/bin/time -f %e"
else
    # BSD time
    TIME_CMD="/usr/bin/time -p"
fi


# --- Основной Цикл Тестирования ---
echo "binary_name,file_name,num_threads,result_value,time_sec"

for input_file in "$DATA_DIR"/*.txt; do
    [ -e "$input_file" ] || continue
    for t in "${THREADS[@]}"; do
        #echo "Running: $(basename "$BINARY_PATH") | File: $(basename "$input_file") | Threads: $t" >&2
        
        export OMP_NUM_THREADS=$t
        
        # Запускаем команду и перехватываем ВЕСЬ вывод (и stdout, и stderr)
        # `2>&1` перенаправляет stderr в stdout, чтобы мы могли его обработать
        command_output=$({ $TIME_CMD "$BINARY_PATH" "$input_file"; } 2>&1)
        
        # Проверяем код возврата последней команды в конвейере/группе
        exit_code=${PIPESTATUS[0]}

        if [ $exit_code -ne 0 ]; then
            exec_time="ERROR"
            result_value="FAILED_EXECUTION"
        else
            # Разбираем смешанный вывод
            # BSD time выводит 3 строки в stderr. GNU time - одну.
            if [[ "$TIME_CMD" == "/usr/bin/time -p" ]]; then
                # BSD time
                # Пример вывода:
                # <result_value_from_program>\nreal 0.08\nuser 0.05\nsys 0.02
                # Извлекаем время (второе слово из строки, начинающейся с "real")
                exec_time=$(echo "$command_output" | grep '^real' | awk '{print $2}')
                # Извлекаем результат (все, что не является выводом `time`)
                result_value=$(echo "$command_output" | grep -v -e '^real' -e '^user' -e '^sys')
            else
                # GNU time
                # Пример вывода:
                # <result_value_from_program>\n0.08
                # Извлекаем время (последняя строка)
                exec_time=$(echo "$command_output" | tail -n 1)
                # Извлекаем результат (все, кроме последней строки)
                result_value=$(echo "$command_output" | head -n -1)
            fi
        fi
        
        # Убираем возможные переводы строк из результата
        result_value=$(echo "$result_value" | tr -d '\n\r')

        echo "$(basename "$BINARY_PATH"),$(basename "$input_file"),$t,$result_value,$exec_time"
    done
done

#echo "All tests finished." >&2