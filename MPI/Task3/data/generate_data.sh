#!/bin/bash

# ==============================================================================
# generate_data.sh - Генератор конфигурационных файлов для Task 3
#
# Генерирует файл с конфигурацией для измерения времени передачи данных
# между двумя процессами (ping-pong)
#
# Формат файла:
# Строка 1: размер сообщения в байтах
# Строка 2: пара номеров процессов (например: 0 16)
# Строка 3: количество итераций
#
# Использование:
#   ./generate_data.sh <message_size> <proc1> <proc2> <num_iterations> <output_file>
#
# Пример:
#   ./generate_data.sh 10000 0 16 1000 config_10kb_0_16.txt
# ==============================================================================

# Проверка аргументов
if [ $# -ne 5 ]; then
    echo "Usage: $0 <message_size> <proc1> <proc2> <num_iterations> <output_file>" >&2
    echo "Example: $0 10000 0 16 1000 config_10kb_0_16.txt" >&2
    exit 1
fi

MESSAGE_SIZE=$1
PROC1=$2
PROC2=$3
NUM_ITERATIONS=$4
OUTPUT_FILE=$5

# Проверка что message_size - положительное число
if ! [[ "$MESSAGE_SIZE" =~ ^[0-9]+$ ]]; then
    echo "Error: message_size must be a non-negative integer" >&2
    exit 1
fi

# Проверка что proc1 и proc2 - неотрицательные числа
if ! [[ "$PROC1" =~ ^[0-9]+$ ]] || ! [[ "$PROC2" =~ ^[0-9]+$ ]]; then
    echo "Error: proc1 and proc2 must be non-negative integers" >&2
    exit 1
fi

# Проверка что proc1 != proc2
if [ "$PROC1" -eq "$PROC2" ]; then
    echo "Error: proc1 and proc2 must be different" >&2
    exit 1
fi

# Проверка что num_iterations - положительное число
if ! [[ "$NUM_ITERATIONS" =~ ^[1-9][0-9]*$ ]]; then
    echo "Error: num_iterations must be a positive integer" >&2
    exit 1
fi

echo "Generating configuration file..." >&2

# Генерируем файл конфигурации
cat > "$OUTPUT_FILE" << EOF
$MESSAGE_SIZE
$PROC1 $PROC2
$NUM_ITERATIONS
EOF

if [ $? -eq 0 ]; then
    echo "Successfully generated configuration in $OUTPUT_FILE" >&2
    echo "  Message size: $MESSAGE_SIZE bytes" >&2
    echo "  Process pair: $PROC1 <-> $PROC2" >&2
    echo "  Iterations: $NUM_ITERATIONS" >&2
else
    echo "Error: Failed to generate configuration" >&2
    exit 1
fi