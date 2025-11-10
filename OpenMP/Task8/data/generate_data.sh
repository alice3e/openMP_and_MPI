#!/bin/bash

# ==============================================================================
# generate_data.sh
# Скрипт для генерации входных файлов с векторами для Task8
# Формат: vector_length num_vectors
#         vector1_elements
#         vector2_elements
#         ...
# ==============================================================================



# Функция для генерации файла с векторами
# Аргументы: vector_length num_vectors filename
generate_vectors_file() {
    local vec_len=$1
    local num_vecs=$2
    local filename=$3
    
    echo "$vec_len $num_vecs" > "$filename"
    
    # Генерируем случайные векторы
    for ((v=0; v<num_vecs; v++)); do
        for ((i=0; i<vec_len; i++)); do
            # Генерируем случайное число от 0 до 100
            echo -n "$((RANDOM % 100)) " >> "$filename"
        done
        echo "" >> "$filename"
    done
    
    echo "Created: $filename (length=$vec_len, count=$num_vecs)"
}



echo "Generating vector data files..."
echo "================================"

# Различные комбинации длины векторов и их количества

# Малые векторы, много пар
generate_vectors_file 100 10 "vectors_100_x10.txt"
generate_vectors_file 100 50 "vectors_100_x50.txt"
generate_vectors_file 100 100 "vectors_100_x100.txt"

# Средние векторы
generate_vectors_file 1000 10 "vectors_1000_x10.txt"
generate_vectors_file 1000 50 "vectors_1000_x50.txt"
generate_vectors_file 1000 100 "vectors_1000_x100.txt"

# Большие векторы
generate_vectors_file 10000 10 "vectors_10000_x10.txt"
generate_vectors_file 10000 50 "vectors_10000_x50.txt"
generate_vectors_file 10000 100 "vectors_10000_x100.txt"

# Очень большие векторы
generate_vectors_file 100000 10 "vectors_100000_x10.txt"
generate_vectors_file 100000 50 "vectors_100000_x50.txt"
generate_vectors_file 100000 100 "vectors_100000_x100.txt"
generate_vectors_file 100000 500 "vectors_100000_x500.txt"

echo "================================"
echo "Data generation complete!"
echo "Total files created: $(ls -1 vectors_*.txt 2>/dev/null | wc -l)"