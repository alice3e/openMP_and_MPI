#!/bin/bash

# ==============================================================================
# run_tests_mpi.sh - Скрипт для автоматизированного запуска MPI тестов
#
# Особенности:
# 1. MPI программа запускается через mpirun с разным количеством процессов
# 2. Программа сама измеряет время и выводит результат в формате "result time"
# 3. Каждый тест запускается несколько раз для получения надежных данных
# 4. Итоговые данные сортируются для удобства анализа
# 5. Поддерживает корректное прерывание (Ctrl+C) с сохранением результатов
#
# Использование:
# ./run_tests_mpi.sh --binary-path <path> --data-dir <path> --num-retries <N>
#
# Пример:
# ./run_tests_mpi.sh --binary-path ./bin/task1_min_vector --data-dir ./data --num-retries 5 > docs/results.csv
# ==============================================================================

# --- Конфигурация Тестов ---
# Количество MPI процессов для тестирования
PROCESSES=(1 2 4 8 16 24 32 48 64 96 128 144 160)

# --- Функции ---

# Функция для вывода справки
print_usage() {
    echo "Usage: $0 --binary-path <path> --data-dir <path> --num-retries <N>"
    echo "  --binary-path:   Путь к скомпилированному исполняемому файлу."
    echo "  --data-dir:      Путь к директории с входными .txt файлами."
    echo "  --num-retries:   Количество запусков каждого теста для усреднения."
}

# Функция для обработки прерывания (Ctrl+C или scancel)
process_and_exit() {
    echo "" >&2
    echo "========================================" >&2
    echo ">>> INTERRUPTED! Processing collected results... <<<" >&2
    echo "========================================" >&2
    
    if [ -s "$TMP_RESULTS_FILE" ] && [ $(wc -l < "$TMP_RESULTS_FILE") -gt 1 ]; then
        # Выводим результаты в stdout (для перенаправления в файл)
        head -n 1 "$TMP_RESULTS_FILE"
        tail -n +2 "$TMP_RESULTS_FILE" | sort -t',' -k1,1 -k2,2 -k3,3n -k5,5n
        
        # ДУБЛИРУЕМ результаты в stderr для восстановления
        echo "" >&2
        echo "========================================" >&2
        echo "BACKUP: Results saved to stderr below" >&2
        echo "========================================" >&2
        head -n 1 "$TMP_RESULTS_FILE" >&2
        tail -n +2 "$TMP_RESULTS_FILE" | sort -t',' -k1,1 -k2,2 -k3,3n -k5,5n >&2
        echo "" >&2
        echo "========================================" >&2
        echo "Total lines: $(wc -l < "$TMP_RESULTS_FILE")" >&2
        echo "To recover: copy from slurm-*.err file" >&2
        echo "========================================" >&2
    else
        echo ">>> No complete results to process. Exiting. <<<" >&2
    fi
    
    exit 130
}

# --- Парсинг и Валидация Аргументов ---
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

# --- Инициализация и Установка Ловушек (Traps) ---

# Создаем временный файл для хранения несортированных результатов
TMP_RESULTS_FILE=$(mktemp)

# Удаление временного файла при любом завершении
trap 'rm -f "$TMP_RESULTS_FILE"' EXIT

# Обработка прерываний:
# INT - Ctrl+C в интерактивном режиме
# TERM - scancel или kill (SLURM по умолчанию)
# HUP - потеря соединения
trap process_and_exit INT TERM HUP

# --- Основной Цикл Тестирования ---

# Записываем заголовок во временный файл
# Изменено: num_threads -> num_processes для MPI
echo "binary_name,file_name,num_processes,run_id,time_sec,result_value" > "$TMP_RESULTS_FILE"

# Основной цикл по файлам, процессам и повторениям
for input_file in "$DATA_DIR"/*.txt; do
    [ -e "$input_file" ] || continue
    for np in "${PROCESSES[@]}"; do
        echo "Running configuration: $(basename "$BINARY_PATH") | $(basename "$input_file") | ${np} processes (${NUM_RETRIES} retries)..." >&2
        
        for r in $(seq 1 "$NUM_RETRIES"); do
            # Запуск MPI программы
            # Используем mpirun вместо прямого запуска
            raw_output=$(mpirun -np $np "$BINARY_PATH" "$input_file" 2>&1)
            exit_code=$?

            if [ $exit_code -ne 0 ]; then
                exec_time="ERROR"
                result_value="FAILED_EXECUTION"
                echo "  Warning: Run $r failed with exit code $exit_code" >&2
            else
                # Парсим вывод "result time"
                read -r result_value exec_time <<< "$raw_output"
                
                # Проверка на корректность данных
                if [ -z "$result_value" ] || [ -z "$exec_time" ]; then
                    exec_time="ERROR"
                    result_value="INVALID_OUTPUT"
                    echo "  Warning: Run $r produced invalid output" >&2
                fi
            fi
            
            # Записываем строку с номером запуска (run_id) во временный файл
            echo "$(basename "$BINARY_PATH"),$(basename "$input_file"),$np,$r,$exec_time,$result_value" >> "$TMP_RESULTS_FILE"
        done
    done
done

# --- Сортировка и Вывод (при НОРМАЛЬНОМ завершении) ---

echo ">>> All tests finished normally. Processing results... <<<" >&2

# Выводим заголовок в stdout
head -n 1 "$TMP_RESULTS_FILE"

# Сортируем данные из временного файла и выводим в stdout
# tail -n +2 - пропускает заголовок
# sort -t',' - используем запятую как разделитель
# -k1,1 - сортировать по 1-му полю (имя бинарника)
# -k2,2 - затем по 2-му полю (имя файла)
# -k3,3n - затем по 3-му полю (число процессов) численно (-n)
# -k5,5n - затем по 5-му полю (время) численно (-n)
tail -n +2 "$TMP_RESULTS_FILE" | sort -t',' -k1,1 -k2,2 -k3,3n -k5,5n