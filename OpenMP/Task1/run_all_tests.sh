#!/bin/bash

# ==============================================================================
# run_all_tests.sh (v5 - Graceful Interrupt Handling)
#
# Скрипт для автоматизированного запуска тестов производительности.
#
# Особенности:
# 1. C++ программа сама измеряет время и выводит результат в формате "result time".
# 2. Каждый тест запускается несколько раз для получения надежных данных.
# 3. Итоговые данные на выходе сортируются для удобства анализа.
# 4. Поддерживает корректное прерывание (Ctrl+C) с сохранением уже
#    собранных результатов.
#
# Использование:
# ./run_all_tests.sh --binary-path <path> --data-dir <path> --num-retries <N>
#
# Пример:
# ./run_all_tests.sh --binary-path ./bin/prog --data-dir ./data --num-retries 5 > results.csv
# ==============================================================================

# --- Конфигурация Тестов ---
# Задайте здесь массив с количеством потоков для тестирования
THREADS=(1 2 4 6 8 10 12 14 ) # 16 24 32

# --- Функции ---

# Функция для вывода справки
print_usage() {
    echo "Usage: $0 --binary-path <path> --data-dir <path> --num-retries <N>"
    echo "  --binary-path:   Путь к скомпилированному исполняемому файлу."
    echo "  --data-dir:      Путь к директории с входными .txt файлами."
    echo "  --num-retries:   Количество запусков каждого теста для усреднения."
}

# Функция для обработки прерывания (Ctrl+C) и вывода промежуточных результатов
process_and_exit() {
    # Добавляем пустую строку для чистоты вывода в терминале после ^C
    echo "" >&2
    echo ">>> Interrupted by user (Ctrl+C). Processing collected results... <<<" >&2

    # Проверяем, есть ли во временном файле данные для обработки (больше одной строки заголовка)
    if [ -s "$TMP_RESULTS_FILE" ] && [ $(wc -l < "$TMP_RESULTS_FILE") -gt 1 ]; then
        # Выполняем ту же логику сортировки и вывода, что и при нормальном завершении
        head -n 1 "$TMP_RESULTS_FILE"
        tail -n +2 "$TMP_RESULTS_FILE" | sort -t',' -k1,1 -k2,2 -k3,3n -k5,5n
    else
        echo ">>> No complete results to process. Exiting. <<<" >&2
    fi
    
    # Завершаем скрипт. После этого сработает ловушка 'EXIT' для удаления временного файла.
    # Код 130 - стандартный код возврата для прерывания по Ctrl+C.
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

# Эта ловушка сработает при ЛЮБОМ завершении скрипта (нормальном, по ошибке, по сигналу)
# и гарантированно удалит временный файл.
trap 'rm -f "$TMP_RESULTS_FILE"' EXIT

# Эта ловушка сработает ТОЛЬКО при получении сигнала INT (Ctrl+C).
# Она вызовет нашу функцию для обработки результатов перед завершением.
trap process_and_exit INT


# --- Основной Цикл Тестирования ---

# Записываем заголовок во временный файл
echo "binary_name,file_name,num_threads,run_id,time_sec,result_value" > "$TMP_RESULTS_FILE"

# Основной цикл по файлам, потокам и повторениям
for input_file in "$DATA_DIR"/*.txt; do
    [ -e "$input_file" ] || continue
    for t in "${THREADS[@]}"; do
        echo "Running configuration: $(basename "$BINARY_PATH") | $(basename "$input_file") | ${t} threads (${NUM_RETRIES} retries)..." >&2
        
        for r in $(seq 1 "$NUM_RETRIES"); do
            export OMP_NUM_THREADS=$t
            
            raw_output=$("$BINARY_PATH" "$input_file")
            exit_code=$?

            if [ $exit_code -ne 0 ]; then
                exec_time="ERROR"
                result_value="FAILED_EXECUTION"
            else
                # Парсим вывод "result time"
                # `read` - это встроенный в bash, более эффективный способ, чем `cut`
                read -r result_value exec_time <<< "$raw_output"
            fi
            
            # Записываем строку с номером запуска (run_id) во временный файл
            echo "$(basename "$BINARY_PATH"),$(basename "$input_file"),$t,$r,$exec_time,$result_value" >> "$TMP_RESULTS_FILE"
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
# -k3,3n - затем по 3-му полю (число потоков) численно (-n)
# -k5,5n - затем по 5-му полю (время) численно (-n)
tail -n +2 "$TMP_RESULTS_FILE" | sort -t',' -k1,1 -k2,2 -k3,3n -k5,5n

ELECTROLUX EEA23210 42000 руб
ELECTROLUX EEA23200 42000 руб
ELECTROLUX KEAD2100 37500 руб
ELECTROLUX EEA71210 38000 руб
ELECTROLUX EEA12100L 38000 руб
