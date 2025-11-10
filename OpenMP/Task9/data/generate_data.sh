#!/bin/bash

# ==============================================================================
# generate_data.sh
# Скрипт для генерации входных файлов для Task9
# Формат: parallelism_type
#         matrix_size
# ==============================================================================

# Функция для генерации файла с параметрами
# Аргументы: parallelism_type matrix_size filename
generate_params_file() {
    local par_type=$1
    local size=$2
    local filename=$3
    
    echo "$par_type" > "$filename"
    echo "$size" >> "$filename"
    
    echo "Created: $filename (type=$par_type, size=${size}x${size})"
}

echo "Generating parameter files for Task9..."
echo "========================================"

# Типы параллелизма для тестирования
TYPES=("sequential" "no_nested" "nested" "collapse")

# Размеры матриц для тестирования
SIZES=(100 500 1000 2000 5000 10000)

# Генерируем файлы для каждой комбинации
for type in "${TYPES[@]}"; do
    for size in "${SIZES[@]}"; do
        filename="${type}_${size}.txt"
        generate_params_file "$type" "$size" "$filename"
    done
done

echo "========================================"
echo "Data generation complete!"
echo "Total files created: $(ls -1 *.txt 2>/dev/null | wc -l)"
echo ""
echo "File naming convention: {type}_{size}.txt"
echo "Types: sequential, no_nested, nested, collapse"
echo "Sizes: 100, 500, 1000, 2000, 5000, 10000"