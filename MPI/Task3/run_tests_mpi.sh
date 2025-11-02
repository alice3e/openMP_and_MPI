#!/bin/bash

# ==============================================================================
# run_tests_task3.sh - Специальный скрипт для Task 3
#
# Отличия от обычного run_tests_mpi.sh:
# 1. Читает топологию из конфигурационного файла
# 2. Определяет необходимое количество процессов автоматически
# 3. Запускает программу с правильным количеством процессов
#
# Использование:
# ./run_tests_task3.sh --binary-path <path> --data-dir <path> --num-retries <N>
#
# Пример:
# ./run_tests_task3.sh --binary-path ./bin/task3_message_passing --data-dir ./data --num-retries 3 > docs/results.csv
# ==============================================================================

# --- Функции ---

print_usage() {
    echo "Usage: $0 --binary-path <path> --data-dir <path> --num-retries <N>"
    echo "  --binary-path:   Путь к скомпилированному исполняемому файлу."
    echo "  --data-dir:      Путь к директории с входными .txt файлами."
    echo "  --num-retries:   Количество запусков каждого теста для усреднения."
}

# Функция для обработки прерывания
process_and_exit() {
    echo "" >&2
    echo "========================================" >&2
    echo ">>> INTERRUPTED! Processing collected results... <<<" >&2
    echo "========================================" >&2
    
    if [ -s "$TMP_RESULTS_FILE" ] && [ $(wc -l < "$TMP_RESULTS_FILE") -gt 1 ]; then
        head -n 1 "$TMP_RESULTS_FILE"
        tail -n +2 "$TMP_RESULTS_FILE" | sort -t',' -k1,1 -k2,2 -k3,3n -k5,5n
        
        echo "" >&2
        echo "========================================" >&2
        echo "BACKUP: Results saved to stderr below" >&2
        echo "========================================" >&2
        head -n 1 "$TMP_RESULTS_FILE" >&2
        tail -n +2 "$TMP_RESULTS_FILE" | sort -t',' -k1,1 -k2,2 -k3,3n -k5,5n >&2
        echo "" >&2
        echo "========================================" >&2
        echo "Total lines: $(wc -l < "$TMP_RESULTS_FILE")" >&2
        echo "========================================" >&2
    else
        echo ">>> No complete results to process. Exiting. <<<" >&2
    fi
    
    exit 130
}

# --- Парсинг аргументов ---
BINARY_PATH=""
DATA_DIR=""
NUM_RETRIES=1

while [[ $# -gt 0 ]]; do
    key="$1"
    case $key in
        --binary-path) BINARY_PATH="$2"; shift; shift;;
        --data-dir) DATA_DIR="$2"; shift; shift;;
        --num-retries) NUM_RETRIES="$2"; shift; shift;;
        *) echo "Error: Unknown argument $1" >&2; print_usage >&2; exit 1;;
    esac
done

if [ -z "$BINARY_PATH" ] || [ -z "$DATA_DIR" ] || ! [[ "$NUM_RETRIES" =~ ^[1-9][0-9]*$ ]]; then
    echo "Error: Missing or invalid arguments." >&2
    print_usage >&2
    exit 1
fi

if [ ! -f "$BINARY_PATH" ] || [ ! -x "$BINARY_PATH" ] || [ ! -d "$DATA_DIR" ]; then
    echo "Error: Check that binary path and data directory are correct." >&2
    exit 1
fi

# --- Инициализация ---
TMP_RESULTS_FILE=$(mktemp)
trap 'rm -f "$TMP_RESULTS_FILE"' EXIT
trap process_and_exit INT TERM HUP

# Заголовок CSV
echo "binary_name,file_name,num_processes,run_id,time_sec,result_value" > "$TMP_RESULTS_FILE"

# --- Основной цикл ---
for config_file in "$DATA_DIR"/*.txt; do
    [ -e "$config_file" ] || continue
    
    # Читаем топологию из файла (строка 2)
    topology=$(sed -n '2p' "$config_file")
    
    # Определяем максимальный номер процесса в топологии
    max_proc=0
    for proc in $topology; do
        if [ $proc -gt $max_proc ]; then
            max_proc=$proc
        fi
    done
    
    # Количество процессов = максимальный номер + 1
    num_processes=$((max_proc + 1))
    
    echo "Running configuration: $(basename "$BINARY_PATH") | $(basename "$config_file") | ${num_processes} processes (topology: $topology) (${NUM_RETRIES} retries)..." >&2
    
    for r in $(seq 1 "$NUM_RETRIES"); do
        # Запуск MPI программы с правильным количеством процессов
        raw_output=$(mpirun -np $num_processes "$BINARY_PATH" "$config_file" 2>&1)
        exit_code=$?

        if [ $exit_code -ne 0 ]; then
            exec_time="ERROR"
            result_value="FAILED_EXECUTION"
            echo "  Warning: Run $r failed with exit code $exit_code" >&2
        else
            # Парсим вывод "bandwidth time"
            read -r result_value exec_time <<< "$raw_output"
            
            if [ -z "$result_value" ] || [ -z "$exec_time" ]; then
                exec_time="ERROR"
                result_value="INVALID_OUTPUT"
                echo "  Warning: Run $r produced invalid output" >&2
            fi
        fi
        
        # Записываем результат
        echo "$(basename "$BINARY_PATH"),$(basename "$config_file"),$num_processes,$r,$exec_time,$result_value" >> "$TMP_RESULTS_FILE"
    done
done

# --- Вывод результатов ---
echo ">>> All tests finished normally. Processing results... <<<" >&2

head -n 1 "$TMP_RESULTS_FILE"
tail -n +2 "$TMP_RESULTS_FILE" | sort -t',' -k1,1 -k2,2 -k3,3n -k5,5n