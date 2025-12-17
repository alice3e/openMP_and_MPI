#!/bin/bash

# ==============================================================================
# run_tests_mpi.sh - Скрипт для автоматизированного запуска MPI тестов Task 5
#
# Особенности:
# 1. Тестирует различные паттерны коммуникации
# 2. Варьирует баланс между вычислениями и коммуникациями
# 3. Каждый тест запускается несколько раз для получения надежных данных
# 4. Итоговые данные сортируются для удобства анализа
# 5. Поддерживает корректное прерывание (Ctrl+C) с сохранением результатов
#
# Использование:
# ./run_tests_mpi.sh --binary-path <path> --num-retries <N>
#
# Пример:
# ./run_tests_mpi.sh --binary-path ./bin/task5_compute_comm_balance --num-retries 3 > docs/results.csv
# ==============================================================================

# --- Конфигурация Тестов ---
# Количество MPI процессов для тестирования
PROCESSES=(1 2 4 8 16 32 64)

# Паттерны коммуникации
PATTERNS=("ring" "alltoall" "broadcast" "reduce")

# Время вычислений в микросекундах (0 = только коммуникации)
COMPUTE_TIMES=(0 100 500 1000 5000 10000)

# Размеры сообщений (в количестве double элементов)
MESSAGE_SIZES=(128 1024 8192)

# Количество итераций
NUM_ITERATIONS=50

# --- Функции ---

# Функция для вывода справки
print_usage() {
    echo "Usage: $0 --binary-path <path> --num-retries <N>"
    echo "  --binary-path:   Путь к скомпилированному исполняемому файлу."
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
        tail -n +2 "$TMP_RESULTS_FILE" | sort -t',' -k1,1 -k2,2 -k3,3n -k4,4n -k5,5n -k7,7n
        
        # ДУБЛИРУЕМ результаты в stderr для восстановления
        echo "" >&2
        echo "========================================" >&2
        echo "BACKUP: Results saved to stderr below" >&2
        echo "========================================" >&2
        head -n 1 "$TMP_RESULTS_FILE" >&2
        tail -n +2 "$TMP_RESULTS_FILE" | sort -t',' -k1,1 -k2,2 -k3,3n -k4,4n -k5,5n -k7,7n >&2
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
echo "binary_name,pattern,compute_us,message_size,num_processes,run_id,time_sec,checksum" > "$TMP_RESULTS_FILE"

# Основной цикл по паттернам, параметрам и процессам
for pattern in "${PATTERNS[@]}"; do
    for compute_us in "${COMPUTE_TIMES[@]}"; do
        for message_size in "${MESSAGE_SIZES[@]}"; do
            for np in "${PROCESSES[@]}"; do
                # Пропускаем конфигурации с 1 процессом для некоторых паттернов
                if [ $np -eq 1 ] && [ "$pattern" != "broadcast" ] && [ "$pattern" != "reduce" ]; then
                    continue
                fi
                
                echo "Running: $(basename "$BINARY_PATH") | $pattern | compute=${compute_us}us | msg=${message_size} | ${np} processes (${NUM_RETRIES} retries)..." >&2
                
                for r in $(seq 1 "$NUM_RETRIES"); do
                    # Запуск MPI программы с параметрами
                    raw_output=$(mpirun -np $np "$BINARY_PATH" "$pattern" "$compute_us" "$message_size" "$NUM_ITERATIONS" 2>&1)
                    exit_code=$?

                    if [ $exit_code -ne 0 ]; then
                        exec_time="ERROR"
                        checksum="FAILED_EXECUTION"
                        echo "  Warning: Run $r failed with exit code $exit_code" >&2
                    else
                        # Парсим вывод "checksum time"
                        read -r checksum exec_time <<< "$raw_output"
                        
                        # Проверка на корректность данных
                        if [ -z "$checksum" ] || [ -z "$exec_time" ]; then
                            exec_time="ERROR"
                            checksum="INVALID_OUTPUT"
                            echo "  Warning: Run $r produced invalid output" >&2
                        fi
                    fi
                    
                    # Записываем строку во временный файл
                    echo "$(basename "$BINARY_PATH"),$pattern,$compute_us,$message_size,$np,$r,$exec_time,$checksum" >> "$TMP_RESULTS_FILE"
                done
            done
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
# -k2,2 - затем по 2-му полю (паттерн)
# -k3,3n - затем по 3-му полю (время вычислений) численно
# -k4,4n - затем по 4-му полю (размер сообщения) численно
# -k5,5n - затем по 5-му полю (число процессов) численно
# -k7,7n - затем по 7-му полю (время) численно
tail -n +2 "$TMP_RESULTS_FILE" | sort -t',' -k1,1 -k2,2 -k3,3n -k4,4n -k5,5n -k7,7n