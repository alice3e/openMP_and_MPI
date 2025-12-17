#!/bin/bash

# ==============================================================================
# run_tests_mpi.sh - Скрипт для запуска MPI тестов Task 3
#
# Особенности Task 3:
# 1. Всегда запускает на 128 процессах для изоляции
# 2. Только 2 процесса участвуют в ping-pong (указаны параметрами)
# 3. Собирает расширенные метрики производительности
# 4. Параметры передаются через командную строку (не через файлы)
#
# Использование:
# ./run_tests_mpi.sh --binary-path <path> --num-retries <N>
#
# Пример:
# ./run_tests_mpi.sh --binary-path ./bin/task3_message_passing --num-retries 5 > docs/results.csv
# ==============================================================================

# --- Конфигурация ---

# Фиксированное количество процессов для изоляции
FIXED_NUM_PROCESSES=128

# Пары процессов для тестирования
# Same node: процессы на одном узле (предполагаем 16 процессов на узел)
PROC_SAME_1=0
PROC_SAME_2=8

# Diff nodes: процессы на разных узлах
PROC_DIFF_1=0
PROC_DIFF_2=16

# Массив размеров сообщений для тестирования (в байтах)
MESSAGE_SIZES=(
    1          # 1 byte
    10         # 10 bytes
    100        # 100 bytes
    1024       # 1 KB
    10240      # 10 KB
    102400     # 100 KB
    1048576    # 1 MB
    10485760   # 10 MB
)

# Функция для определения количества итераций в зависимости от размера сообщения
get_iterations() {
    local size=$1
    if [ $size -le 64 ]; then
        echo 20000
    elif [ $size -le 1024 ]; then
        echo 5000
    elif [ $size -le 65536 ]; then
        echo 2000
    elif [ $size -le 524288 ]; then
        echo 500
    elif [ $size -le 2097152 ]; then
        echo 200
    else
        echo 50
    fi
}

# --- Функции ---

print_usage() {
    echo "Usage: $0 --binary-path <path> --num-retries <N>"
    echo "  --binary-path:   Путь к скомпилированному исполняемому файлу."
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
NUM_RETRIES=1

while [[ $# -gt 0 ]]; do
    key="$1"
    case $key in
        --binary-path) BINARY_PATH="$2"; shift; shift;;
        --num-retries) NUM_RETRIES="$2"; shift; shift;;
        *) echo "Error: Unknown argument $1" >&2; print_usage >&2; exit 1;;
    esac
done

if [ -z "$BINARY_PATH" ] || ! [[ "$NUM_RETRIES" =~ ^[1-9][0-9]*$ ]]; then
    echo "Error: Missing or invalid arguments." >&2
    print_usage >&2
    exit 1
fi

if [ ! -f "$BINARY_PATH" ] || [ ! -x "$BINARY_PATH" ]; then
    echo "Error: Binary path is not valid or not executable." >&2
    exit 1
fi

# --- Инициализация ---
TMP_RESULTS_FILE=$(mktemp)
trap 'rm -f "$TMP_RESULTS_FILE"' EXIT
trap process_and_exit INT TERM HUP

# Заголовок CSV с расширенными метриками
echo "message_size,proc1,proc2,location,num_iterations,run_id,total_time,avg_rtt,min_rtt,max_rtt,bandwidth_bytes_per_sec,latency_us" > "$TMP_RESULTS_FILE"

# --- Основной цикл ---

# Тестируем каждый размер сообщения с обеими парами процессов
for size in "${MESSAGE_SIZES[@]}"; do
    iters=$(get_iterations $size)
    
    # Форматируем размер для вывода
    if [ $size -lt 1024 ]; then
        size_str="${size}b"
    elif [ $size -lt 1048576 ]; then
        size_kb=$((size / 1024))
        size_str="${size_kb}kb"
    else
        size_mb=$((size / 1048576))
        size_str="${size_mb}mb"
    fi
    
    # Тест 1: Same node
    echo "Running: $(basename "$BINARY_PATH") | size=$size_str | same_node ($PROC_SAME_1-$PROC_SAME_2) | iters=$iters (${NUM_RETRIES} retries)..." >&2
    
    for r in $(seq 1 "$NUM_RETRIES"); do
        # Запуск MPI программы: message_size proc1 proc2 num_iterations
        raw_output=$(mpirun -np $FIXED_NUM_PROCESSES "$BINARY_PATH" "$size" "$PROC_SAME_1" "$PROC_SAME_2" "$iters" 2>&1)
        exit_code=$?

        if [ $exit_code -ne 0 ]; then
            echo "  Warning: Run $r failed with exit code $exit_code" >&2
            echo "$size,$PROC_SAME_1,$PROC_SAME_2,same_node,$iters,$r,ERROR,ERROR,ERROR,ERROR,ERROR,ERROR" >> "$TMP_RESULTS_FILE"
        else
            # Парсим CSV вывод: message_size,proc1,proc2,location,num_iterations,total_time,avg_rtt,min_rtt,max_rtt,bandwidth_bytes_per_sec,latency_us
            IFS=',' read -r msg_size proc1 proc2 location num_iters total_time avg_rtt min_rtt max_rtt bandwidth latency <<< "$raw_output"
            
            if [ -z "$total_time" ] || [ -z "$bandwidth" ]; then
                echo "  Warning: Run $r produced invalid output" >&2
                echo "$size,$PROC_SAME_1,$PROC_SAME_2,same_node,$iters,$r,ERROR,ERROR,ERROR,ERROR,ERROR,ERROR" >> "$TMP_RESULTS_FILE"
            else
                # Записываем результат с добавлением run_id
                echo "$msg_size,$proc1,$proc2,$location,$num_iters,$r,$total_time,$avg_rtt,$min_rtt,$max_rtt,$bandwidth,$latency" >> "$TMP_RESULTS_FILE"
            fi
        fi
    done
    
    # Тест 2: Diff nodes
    echo "Running: $(basename "$BINARY_PATH") | size=$size_str | diff_nodes ($PROC_DIFF_1-$PROC_DIFF_2) | iters=$iters (${NUM_RETRIES} retries)..." >&2
    
    for r in $(seq 1 "$NUM_RETRIES"); do
        raw_output=$(mpirun -np $FIXED_NUM_PROCESSES "$BINARY_PATH" "$size" "$PROC_DIFF_1" "$PROC_DIFF_2" "$iters" 2>&1)
        exit_code=$?

        if [ $exit_code -ne 0 ]; then
            echo "  Warning: Run $r failed with exit code $exit_code" >&2
            echo "$size,$PROC_DIFF_1,$PROC_DIFF_2,diff_node,$iters,$r,ERROR,ERROR,ERROR,ERROR,ERROR,ERROR" >> "$TMP_RESULTS_FILE"
        else
            IFS=',' read -r msg_size proc1 proc2 location num_iters total_time avg_rtt min_rtt max_rtt bandwidth latency <<< "$raw_output"
            
            if [ -z "$total_time" ] || [ -z "$bandwidth" ]; then
                echo "  Warning: Run $r produced invalid output" >&2
                echo "$size,$PROC_DIFF_1,$PROC_DIFF_2,diff_node,$iters,$r,ERROR,ERROR,ERROR,ERROR,ERROR,ERROR" >> "$TMP_RESULTS_FILE"
            else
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