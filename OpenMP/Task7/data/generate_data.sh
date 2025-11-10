#!/bin/bash

# ==============================================================================
# generate_data.sh
# Скрипт для генерации входных файлов для тестирования различных методов
# редукции в OpenMP (builtin, atomic, critical, lock, local_sums)
# ==============================================================================

# Создаем директорию data, если её нет
mkdir -p "$(dirname "$0")"

# Функция для создания файла с параметрами
# Аргументы: N reduction_type filename
generate_file() {
    local n=$1
    local reduction_type=$2
    local filename=$3
    
    echo "$n" > "$filename"
    echo "$reduction_type" >> "$filename"
    
    echo "Created: $filename (N=$n, type=$reduction_type)"
}

# Переходим в директорию data
cd "$(dirname "$0")"

echo "Generating test data files for reduction methods..."
echo "===================================================="

# Типы редукции для тестирования
REDUCTION_TYPES=("builtin" "atomic" "critical" "lock" "local_sums")

# Размеры задач
SIZES=(1000 10000 100000 1000000)

# Генерируем файлы для каждой комбинации размера и типа редукции
for size in "${SIZES[@]}"; do
    for type in "${REDUCTION_TYPES[@]}"; do
        filename="reduction_${type}_${size}.txt"
        generate_file "$size" "$type" "$filename"
    done
    echo "---"
done

echo "===================================================="
echo "Data generation complete!"
echo "Total files created: $(ls -1 reduction_*.txt 2>/dev/null | wc -l)"