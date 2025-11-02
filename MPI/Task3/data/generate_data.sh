#!/bin/bash

# ==============================================================================
# generate_data.sh - Генератор конфигурационных файлов для Task 3
#
# Генерирует файл с конфигурацией для измерения времени передачи данных
#
# Формат файла:
# Строка 1: размер сообщения в байтах
# Строка 2: последовательность процессов (ring topology)
# Строка 3: количество итераций
#
# Использование:
#   ./generate_data.sh <message_size> <ring_topology> <num_iterations> <output_file>
#
# Пример:
#   ./generate_data.sh 10000 "0 16 32 48" 1000 config_10kb_4nodes.txt
# ==============================================================================

# Проверка аргументов
if [ $# -ne 4 ]; then
    echo "Usage: $0 <message_size> <ring_topology> <num_iterations> <output_file>" >&2
    echo "Example: $0 10000 \"0 16 32 48\" 1000 config_10kb_4nodes.txt" >&2
    exit 1
fi

MESSAGE_SIZE=$1
RING_TOPOLOGY=$2
NUM_ITERATIONS=$3
OUTPUT_FILE=$4

# Проверка что message_size - положительное число
if ! [[ "$MESSAGE_SIZE" =~ ^[1-9][0-9]*$ ]]; then
    echo "Error: message_size must be a positive integer" >&2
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
$RING_TOPOLOGY
$NUM_ITERATIONS
EOF

if [ $? -eq 0 ]; then
    echo "Successfully generated configuration in $OUTPUT_FILE" >&2
    echo "  Message size: $MESSAGE_SIZE bytes" >&2
    echo "  Ring topology: $RING_TOPOLOGY" >&2
    echo "  Iterations: $NUM_ITERATIONS" >&2
else
    echo "Error: Failed to generate configuration" >&2
    exit 1
fi