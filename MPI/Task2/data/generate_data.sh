#!/bin/bash

# ==============================================================================
# generate_data.sh - Генератор тестовых данных для Task 2 (скалярное произведение)
#
# Генерирует файл с ДВУМЯ векторами случайных чисел с плавающей точкой
# в диапазоне от -10000.0 до 10000.0
#
# Формат файла:
# Первая строка: вектор A (числа через пробел)
# Вторая строка: вектор B (числа через пробел)
#
# Использование:
#   ./generate_data.sh <num_elements> <output_file>
#
# Пример:
#   ./generate_data.sh 100000 vectors_1e5.txt
# ==============================================================================

# Проверка аргументов
if [ $# -ne 2 ]; then
    echo "Usage: $0 <num_elements> <output_file>" >&2
    echo "Example: $0 100000 vectors_1e5.txt" >&2
    exit 1
fi

NUM_ELEMENTS=$1
OUTPUT_FILE=$2

# Проверка что num_elements - положительное число
if ! [[ "$NUM_ELEMENTS" =~ ^[1-9][0-9]*$ ]]; then
    echo "Error: num_elements must be a positive integer" >&2
    exit 1
fi

echo "Generating 2 vectors with $NUM_ELEMENTS elements each..." >&2

# Генерируем два вектора
# Используем awk для генерации случайных чисел с плавающей точкой
awk -v n="$NUM_ELEMENTS" '
BEGIN {
    srand()  # Инициализация генератора случайных чисел
    
    # Генерируем первый вектор (A)
    for (i = 1; i <= n; i++) {
        num = (rand() * 20000) - 10000
        printf "%.17f", num
        if (i < n) printf " "
    }
    printf "\n"
    
    # Генерируем второй вектор (B)
    for (i = 1; i <= n; i++) {
        num = (rand() * 20000) - 10000
        printf "%.17f", num
        if (i < n) printf " "
    }
    printf "\n"
}' > "$OUTPUT_FILE"

if [ $? -eq 0 ]; then
    echo "Successfully generated 2 vectors with $NUM_ELEMENTS elements in $OUTPUT_FILE" >&2
    
    # Выводим размер файла
    file_size=$(du -h "$OUTPUT_FILE" | cut -f1)
    echo "File size: $file_size" >&2
else
    echo "Error: Failed to generate data" >&2
    exit 1
fi