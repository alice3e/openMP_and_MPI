#!/bin/bash

# ==============================================================================
# generate_data.sh
# Скрипт для генерации входных файлов для тестирования различных режимов
# распараллеливания OpenMP (static, dynamic, guided)
# ==============================================================================


# Функция для создания файла с параметрами
# Аргументы: N schedule_type chunk_size filename
generate_file() {
    local n=$1
    local schedule=$2
    local chunk=$3
    local filename=$4
    
    echo "$n" > "$filename"
    echo "$schedule" >> "$filename"
    echo "$chunk" >> "$filename"
    
    echo "Created: $filename (N=$n, schedule=$schedule, chunk=$chunk)"
}

echo "Generating test data files..."
echo "=============================="

# Малые задачи (N = 1000)
generate_file 1000 "static" 0 "for_1000_static.txt"
generate_file 1000 "dynamic" 0 "for_1000_dynamic.txt"
generate_file 1000 "guided" 0 "for_1000_guided.txt"
generate_file 1000 "dynamic" 10 "for_1000_dynamic_chunk_10.txt"
generate_file 1000 "dynamic" 100 "for_1000_dynamic_chunk_100.txt"
generate_file 1000 "guided" 10 "for_1000_guided_chunk_10.txt"
generate_file 1000 "guided" 100 "for_1000_guided_chunk_100.txt"

# Средние задачи (N = 5000)
generate_file 5000 "static" 0 "for_5000_static.txt"
generate_file 5000 "dynamic" 0 "for_5000_dynamic.txt"
generate_file 5000 "guided" 0 "for_5000_guided.txt"
generate_file 5000 "dynamic" 10 "for_5000_dynamic_chunk_10.txt"
generate_file 5000 "dynamic" 100 "for_5000_dynamic_chunk_100.txt"
generate_file 5000 "guided" 10 "for_5000_guided_chunk_10.txt"
generate_file 5000 "guided" 100 "for_5000_guided_chunk_100.txt"

# Большие задачи (N = 10000)
generate_file 10000 "static" 0 "for_10000_static.txt"
generate_file 10000 "dynamic" 0 "for_10000_dynamic.txt"
generate_file 10000 "guided" 0 "for_10000_guided.txt"
generate_file 10000 "dynamic" 10 "for_10000_dynamic_chunk_10.txt"
generate_file 10000 "dynamic" 100 "for_10000_dynamic_chunk_100.txt"
generate_file 10000 "dynamic" 1000 "for_10000_dynamic_chunk_1000.txt"
generate_file 10000 "guided" 10 "for_10000_guided_chunk_10.txt"
generate_file 10000 "guided" 100 "for_10000_guided_chunk_100.txt"
generate_file 10000 "guided" 1000 "for_10000_guided_chunk_1000.txt"

echo "=============================="
echo "Data generation complete!"
echo "Total files created: $(ls -1 for_*.txt 2>/dev/null | wc -l)"