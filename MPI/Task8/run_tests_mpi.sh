#!/bin/bash

# ==============================================================================
# run_tests_mpi.sh - Скрипт для автоматизированного запуска MPI тестов Task 8
#
# Особенности:
# 1. Тестирует три метода передачи производных типов данных
# 2. Программа принимает параметры через командную строку (без файлов)
# 3. ИНКРЕМЕНТАЛЬНОЕ СОХРАНЕНИЕ: результаты записываются после каждой итерации
# 4. При падении теста сохраняются все собранные данные
# 5. Поддерживает корректное прерывание (Ctrl+C) с сохранением результатов
#
# Использование:
# ./run_tests_mpi.sh --binary-path <path> --output-file <path> --num-retries <N>
#
# Пример:
# ./run_tests_mpi.sh --binary-path ./bin/task8_derived_types --output-file docs/results.csv --num-retries 3
# ==============================================================================

# --- Конфигурация Тестов ---
# Количество MPI процессов (минимум 2 для этой задачи)
PROCESSES=(2 4 8 16 32 64)

# Методы передачи данных
METHODS=("struct" "pack" "separate")

# Количество структур для передачи
NUM_STRUCTS=(5 25 100 500)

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
    echo "binary_name,method,num_structs,num_processes,run_id,total_time,avg_time" > "$output_file"
}

# Функция для добавления строки результата в файл
append_result() {
    local output_file="$1"
    local binary_name="$2"
    local method="$3"
    local num_structs="$4"
    local np="$5"
    local run_id="$6"
    local total_time="$7"
    local avg_time="$8"
    
    echo "$binary_name,$method,$num_structs,$np,$run_id,$total_time,$avg_time" >> "$output_file"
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
echo "Starting MPI Task 8 Tests" >&2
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
for method in "${METHODS[@]}"; do
    for num_structs in "${NUM_STRUCTS[@]}"; do
        for np in "${PROCESSES[@]}"; do
            total_tests=$((total_tests + NUM_RETRIES))
        done
    done
done

echo "Total tests to run: $total_tests" >&2
echo "" >&2

# Основной цикл по методам, количеству структур, процессам и повторениям
for method in "${METHODS[@]}"; do
    for num_structs in "${NUM_STRUCTS[@]}"; do
        for np in "${PROCESSES[@]}"; do
            echo "Running: $(basename "$BINARY_PATH") | $method | ${num_structs} structs | ${np} processes (${NUM_RETRIES} retries)..." >&2
            
            for r in $(seq 1 "$NUM_RETRIES"); do
                # Запуск MPI программы с параметрами
                raw_output=$(mpirun -np $np "$BINARY_PATH" "$method" "$num_structs" "$NUM_ITERATIONS" 2>&1)
                exit_code=$?

                if [ $exit_code -ne 0 ]; then
                    total_time="ERROR"
                    avg_time="FAILED_EXECUTION"
                    failed_tests=$((failed_tests + 1))
                    echo "  Warning: Run $r failed with exit code $exit_code" >&2
                else
                    # Парсим вывод "total_time avg_time"
                    read -r total_time avg_time <<< "$raw_output"
                    
                    # Проверка на корректность данных
                    if [ -z "$total_time" ] || [ -z "$avg_time" ]; then
                        total_time="ERROR"
                        avg_time="INVALID_OUTPUT"
                        failed_tests=$((failed_tests + 1))
                        echo "  Warning: Run $r produced invalid output" >&2
                    else
                        completed_tests=$((completed_tests + 1))
                    fi
                fi
                
                # ИНКРЕМЕНТАЛЬНОЕ СОХРАНЕНИЕ: записываем результат сразу после получения
                append_result "$OUTPUT_FILE" "$(basename "$BINARY_PATH")" "$method" "$num_structs" "$np" "$r" "$total_time" "$avg_time"
                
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