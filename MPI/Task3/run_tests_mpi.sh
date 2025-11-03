#!/bin/bash

# ==============================================================================
# run_tests_mpi.sh - Скрипт для запуска MPI тестов Task 3
#
# Особенности Task 3:
# 1. Всегда запускает на 128 процессах для изоляции
# 2. Только 2 процесса участвуют в ping-pong (указаны в конфиге)
# 3. Собирает расширенные метрики производительности
#
# Использование:
# ./run_tests_mpi.sh --binary-path <path> --data-dir <path> --num-retries <N>
#
# Пример:
# ./run_tests_mpi.sh --binary-path ./bin/task3_message_passing --data-dir ./data --num-retries 5 > docs/results.csv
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
        tail -n +2 "$TMP_RESULTS_FILE" | sort -t',' -k1,1n -k4,4 -k2,2n
        
        echo "" >&2
        echo "========================================" >&2
        echo "BACKUP: Results saved to stderr below" >&2
        echo "========================================" >&2
        head -n 1 "$TMP_RESULTS_FILE" >&2
        tail -n +2 "$TMP_RESULTS_FILE" | sort -t',' -k1,1n -k4,4 -k2,2n >&2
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

# Заголовок CSV с расширенными метриками
echo "message_size,proc1,proc2,location,num_iterations,run_id,total_time,avg_rtt,min_rtt,max_rtt,bandwidth_bytes_per_sec,latency_us" > "$TMP_RESULTS_FILE"

# Фиксированное количество процессов для изоляции
FIXED_NUM_PROCESSES=128

# --- Основной цикл ---
for config_file in "$DATA_DIR"/*.txt; do
    [ -e "$config_file" ] || continue
    
    # Читаем конфигурацию из файла
    message_size=$(sed -n '1p' "$config_file")
    process_pair=$(sed -n '2p' "$config_file")
    num_iterations=$(sed -n '3p' "$config_file")
    
    echo "Running configuration: $(basename "$config_file") | size=$message_size | pair=$process_pair | iters=$num_iterations (${NUM_RETRIES} retries)..." >&2
    
    for r in $(seq 1 "$NUM_RETRIES"); do
        # Запуск MPI программы всегда на 128 процессах
        raw_output=$(mpirun -np $FIXED_NUM_PROCESSES "$BINARY_PATH" "$config_file" 2>&1)
        exit_code=$?

        if [ $exit_code -ne 0 ]; then
            echo "  Warning: Run $r failed with exit code $exit_code" >&2
            echo "$message_size,$process_pair,ERROR,$num_iterations,$r,ERROR,ERROR,ERROR,ERROR,ERROR,ERROR" >> "$TMP_RESULTS_FILE"
        else
            # Парсим CSV вывод: message_size,proc1,proc2,location,num_iterations,total_time,avg_rtt,min_rtt,max_rtt,bandwidth_bytes_per_sec,latency_us
            IFS=',' read -r msg_size proc1 proc2 location num_iters total_time avg_rtt min_rtt max_rtt bandwidth latency <<< "$raw_output"
            
            if [ -z "$total_time" ] || [ -z "$bandwidth" ]; then
                echo "  Warning: Run $r produced invalid output: $raw_output" >&2
                echo "$message_size,$process_pair,ERROR,$num_iterations,$r,ERROR,ERROR,ERROR,ERROR,ERROR,ERROR" >> "$TMP_RESULTS_FILE"
            else
                # Записываем результат с добавлением run_id
                echo "$msg_size,$proc1,$proc2,$location,$num_iters,$r,$total_time,$avg_rtt,$min_rtt,$max_rtt,$bandwidth,$latency" >> "$TMP_RESULTS_FILE"
            fi
        fi
    done
done

# --- Вывод результатов ---
echo ">>> All tests finished normally. Processing results... <<<" >&2

# Сортируем по: message_size (числовая), location (алфавитная), proc1 (числовая)
head -n 1 "$TMP_RESULTS_FILE"
tail -n +2 "$TMP_RESULTS_FILE" | sort -t',' -k1,1n -k4,4 -k2,2n