#!/bin/bash

# ==============================================================================
# run_tests_mpi.sh - Скрипт для автоматизированного запуска MPI тестов Task 9
#
# Особенности:
# 1. Тестирует коллективные операции на разных коммуникаторах
# 2. Программа принимает параметры через командную строку (без файлов)
# 3. ИНКРЕМЕНТАЛЬНОЕ СОХРАНЕНИЕ: результаты записываются после каждой итерации
# 4. При падении теста сохраняются все собранные данные
# 5. Поддерживает корректное прерывание (Ctrl+C) с сохранением результатов
#
# Использование:
# ./run_tests_mpi.sh --binary-path <path> --output-file <path> --num-retries <N>
#
# Пример:
# ./run_tests_mpi.sh --binary-path ./bin/task9_grid_communicators --output-file docs/results.csv --num-retries 3
# ==============================================================================

# --- Конфигурация Тестов ---
# Количество MPI процессов (должны образовывать прямоугольную решетку)
PROCESSES=(4 9 16 25 36 49 64)

# Коллективные операции
OPERATIONS=("broadcast" "reduce" "allreduce" "alltoall")

# Размеры данных (в doubles)
DATA_SIZES=(1 10 100)

# Количество итераций для усреднения
NUM_ITERATIONS=5

# --- Функции ---

# Функция для вывода справки
print_usage() {
    echo "Usage: $0 --binary-path <path> --output-file <path> --num-retries <N>"
    echo "  --binary-path:   Путь к скомпилированному исполняемому файлу."
    echo "  --output-file:   Путь к выходному CSV файлу."
    echo "  --num-retries:   Количество запусков каждого теста для усреднения."
}

# Функция для записи заголовка в файл
write_header() {
    local output_file="$1"
    echo "binary_name,operation,data_size,num_processes,grid_rows,grid_cols,run_id,world_time,row_time,col_time" > "$output_file"
}

# Функция для вычисления размеров решетки
compute_grid_dims() {
    local size=$1
    local sqrt_size=$(echo "sqrt($size)" | bc)
    
    # Ищем наибольший делитель, близкий к sqrt
    for ((i=sqrt_size; i>=1; i--)); do
        if [ $((size % i)) -eq 0 ]; then
            echo "$i $((size / i))"
            return
        fi
    done
    
    # Если не нашли (простое число), возвращаем 1 x size
    echo "1 $size"
}

# Функция для добавления строки результата в файл
append_result() {
    local output_file="$1"
    local binary_name="$2"
    local operation="$3"
    local data_size="$4"
    local np="$5"
    local grid_rows="$6"
    local grid_cols="$7"
    local run_id="$8"
    local world_time="$9"
    local row_time="${10}"
    local col_time="${11}"
    
    echo "$binary_name,$operation,$data_size,$np,$grid_rows,$grid_cols,$run_id,$world_time,$row_time,$col_time" >> "$output_file"
}

# Функция для обработки прерывания (Ctrl+C или scancel)
process_and_exit() {
    echo "" >&2
    echo "========================================" >&2
    echo ">>> INTERRUPTED! <<<" >&2
    echo "========================================" >&2
    echo "Results saved to: $OUTPUT_FILE" >&2
    echo "Total lines collected: $(wc -l < "$OUTPUT_FILE")" >&2
    echo "========================================" >&2
    
    exit 130
}

# --- Парсинг и Валидация Аргументов ---
BINARY_PATH=""
OUTPUT_FILE=""
NUM_RETRIES=1

while [[ $# -gt 0 ]]; do
    key="$1"
    case $key in
        --binary-path) BINARY_PATH="$2"; shift; shift;;
        --output-file) OUTPUT_FILE="$2"; shift; shift;;
        --num-retries) NUM_RETRIES="$2"; shift; shift;;
        *) echo "Error: Unknown argument $1" >&2; print_usage >&2; exit 1;;
    esac
done

if [ -z "$BINARY_PATH" ] || [ -z "$OUTPUT_FILE" ] || ! [[ "$NUM_RETRIES" =~ ^[1-9][0-9]*$ ]]; then
    echo "Error: Missing or invalid arguments." >&2
    print_usage >&2
    exit 1
fi

if [ ! -f "$BINARY_PATH" ] || [ ! -x "$BINARY_PATH" ]; then
    echo "Error: Binary path is not valid or not executable." >&2
    exit 1
fi

# --- Инициализация ---

# Создаем директорию для выходного файла, если её нет
OUTPUT_DIR=$(dirname "$OUTPUT_FILE")
mkdir -p "$OUTPUT_DIR"

# Записываем заголовок в выходной файл
write_header "$OUTPUT_FILE"

# Обработка прерываний
trap process_and_exit INT TERM HUP

# --- Основной Цикл Тестирования ---

echo "========================================" >&2
echo "Starting MPI Task 9 Tests" >&2
echo "========================================" >&2
echo "Binary: $BINARY_PATH" >&2
echo "Output: $OUTPUT_FILE" >&2
echo "Retries per test: $NUM_RETRIES" >&2
echo "========================================" >&2
echo "" >&2

total_tests=0
completed_tests=0
failed_tests=0

# Подсчитываем общее количество тестов
for operation in "${OPERATIONS[@]}"; do
    for data_size in "${DATA_SIZES[@]}"; do
        for np in "${PROCESSES[@]}"; do
            total_tests=$((total_tests + NUM_RETRIES))
        done
    done
done

echo "Total tests to run: $total_tests" >&2
echo "" >&2

# Основной цикл по операциям, размерам данных, процессам и повторениям
for operation in "${OPERATIONS[@]}"; do
    for data_size in "${DATA_SIZES[@]}"; do
        for np in "${PROCESSES[@]}"; do
            # Вычисляем размеры решетки
            read grid_rows grid_cols <<< $(compute_grid_dims $np)
            
            echo "Running: $(basename "$BINARY_PATH") | $operation | ${data_size} doubles | ${np} processes (${grid_rows}x${grid_cols}) (${NUM_RETRIES} retries)..." >&2
            
            for r in $(seq 1 "$NUM_RETRIES"); do
                # Запуск MPI программы с параметрами
                raw_output=$(mpirun -np $np "$BINARY_PATH" "$operation" "$data_size" "$NUM_ITERATIONS" 2>&1)
                exit_code=$?

                if [ $exit_code -ne 0 ]; then
                    world_time="ERROR"
                    row_time="ERROR"
                    col_time="FAILED_EXECUTION"
                    failed_tests=$((failed_tests + 1))
                    echo "  Warning: Run $r failed with exit code $exit_code" >&2
                else
                    # Парсим вывод "world_time row_time col_time"
                    read -r world_time row_time col_time <<< "$raw_output"
                    
                    # Проверка на корректность данных
                    if [ -z "$world_time" ] || [ -z "$row_time" ] || [ -z "$col_time" ]; then
                        world_time="ERROR"
                        row_time="ERROR"
                        col_time="INVALID_OUTPUT"
                        failed_tests=$((failed_tests + 1))
                        echo "  Warning: Run $r produced invalid output" >&2
                    else
                        completed_tests=$((completed_tests + 1))
                    fi
                fi
                
                # ИНКРЕМЕНТАЛЬНОЕ СОХРАНЕНИЕ: записываем результат сразу после получения
                append_result "$OUTPUT_FILE" "$(basename "$BINARY_PATH")" "$operation" "$data_size" "$np" "$grid_rows" "$grid_cols" "$r" "$world_time" "$row_time" "$col_time"
                
                # Показываем прогресс
                current_test=$((completed_tests + failed_tests))
                progress=$((current_test * 100 / total_tests))
                echo "  Progress: $current_test/$total_tests ($progress%) - Completed: $completed_tests, Failed: $failed_tests" >&2
            done
        done
    done
done

# --- Финальная Статистика ---

echo "" >&2
echo "========================================" >&2
echo "All tests finished normally!" >&2
echo "========================================" >&2
echo "Total tests run: $total_tests" >&2
echo "Successful: $completed_tests" >&2
echo "Failed: $failed_tests" >&2
echo "" >&2
echo "Results saved to: $OUTPUT_FILE" >&2
echo "Total lines: $(wc -l < "$OUTPUT_FILE")" >&2
echo "========================================" >&2

exit 0