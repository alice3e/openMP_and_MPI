#!/bin/bash

# ==============================================================================
# job.sh - SLURM скрипт для запуска MPI тестов на кластере (Task 3)
#
# Этот скрипт:
# 1. Загружает необходимые модули (OpenMPI, GCC)
# 2. Генерирует тестовые конфигурации для same_node и diff_node
# 3. Компилирует MPI программу
# 4. Запускает все тесты через run_tests_mpi.sh
# 5. Сохраняет результаты в docs/results.csv
#
# Использование:
#   sbatch job.sh                    # Запуск в разделе по умолчанию
#   sbatch -p gnu job.sh             # Запуск в разделе gnu
#
# Проверка статуса:
#   squeue -u $USER                  # Проверить очередь
#   cat slurm-<job_id>.out          # Посмотреть вывод после завершения
#   cat docs/results.csv             # Посмотреть результаты
# ==============================================================================

#SBATCH --job-name=mpi_task3         # Имя задачи
#SBATCH --output=slurm-%j.out        # Файл для stdout (%j = job ID)
#SBATCH --error=slurm-%j.err         # Файл для stderr
#SBATCH --time=06:00:00              # Максимальное время выполнения
#SBATCH --nodes=8                    # Количество узлов
#SBATCH --ntasks=128                 # Максимальное количество задач (процессов)
#SBATCH --cpus-per-task=1            # Количество CPU на задачу
#SBATCH --mem-per-cpu=2G             # Память на CPU

# Вывод информации о задаче
echo "=========================================="
echo "SLURM Job Information"
echo "=========================================="
echo "Job ID: $SLURM_JOB_ID"
echo "Job Name: $SLURM_JOB_NAME"
echo "Node List: $SLURM_JOB_NODELIST"
echo "Number of Nodes: $SLURM_JOB_NUM_NODES"
echo "Number of Tasks: $SLURM_NTASKS"
echo "Working Directory: $(pwd)"
echo "Start Time: $(date)"
echo "=========================================="
echo ""

# --- 1. Загрузка модулей ---
echo ">>> Loading modules..."
module load openmpi
module load gcc/9
module load make

echo "Loaded modules:"
module list
echo ""

# --- 2. Генерация тестовых конфигураций ---
echo ">>> Generating test configurations..."

# Создаем директорию data, если её нет
mkdir -p data

# Функция для определения количества итераций в зависимости от размера сообщения
get_iterations() {
    local size=$1
    if [ $size -le 64 ]; then
        echo 20000
    elif [ $size -le 1024 ]; then
        echo 5000
    elif [ $size -le 65536 ]; then
        echo 2000
    elif [ $size -le 524288 ]; then
        echo 500
    elif [ $size -le 2097152 ]; then
        echo 200
    else
        echo 50
    fi
}

# Определяем пары процессов для тестирования
# Same node: процессы на одном узле (предполагаем 16 процессов на узел)
PROC_SAME_1=0
PROC_SAME_2=8

# Diff nodes: процессы на разных узлах
PROC_DIFF_1=0
PROC_DIFF_2=16

# Массив размеров сообщений для тестирования
MESSAGE_SIZES=(
    1          # 1 byte
    10         # 10 bytes
    100        # 100 bytes
    1024       # 1 KB
    10240      # 10 KB
    102400     # 100 KB
    1048576    # 1 MB
    10485760   # 10 MB
)

# Генерируем конфигурации для каждого размера сообщения
for size in "${MESSAGE_SIZES[@]}"; do
    iters=$(get_iterations $size)
    
    # Форматируем размер для имени файла
    if [ $size -lt 1024 ]; then
        size_str="${size}b"
    elif [ $size -lt 1048576 ]; then
        size_kb=$((size / 1024))
        size_str="${size_kb}kb"
    else
        size_mb=$((size / 1048576))
        size_str="${size_mb}mb"
    fi
    
    echo "  Generating configs for $size_str ($size bytes, $iters iterations)..."
    
    # Same node configuration
    ./data/generate_data.sh $size $PROC_SAME_1 $PROC_SAME_2 $iters "data/config_${size_str}_same_node.txt"
    
    # Diff nodes configuration
    ./data/generate_data.sh $size $PROC_DIFF_1 $PROC_DIFF_2 $iters "data/config_${size_str}_diff_nodes.txt"
done

echo "Test configuration generation completed."
echo ""

# --- 3. Компиляция программы ---
echo ">>> Compiling MPI program..."
make clean
make

if [ $? -ne 0 ]; then
    echo "ERROR: Compilation failed!"
    exit 1
fi

echo "Compilation successful."
echo ""

# --- 4. Запуск тестов ---
echo ">>> Running MPI tests..."
echo "This may take a while depending on data sizes and number of processes..."
echo ""

# Создаем директорию для результатов
mkdir -p docs

# Запускаем тесты с 5 повторениями каждого
# Результаты сохраняются в docs/results.csv
./run_tests_mpi.sh \
    --binary-path ./bin/task3_message_passing \
    --data-dir ./data \
    --num-retries 5 \
    > docs/results.csv

if [ $? -ne 0 ]; then
    echo "ERROR: Tests failed!"
    exit 1
fi

echo ""
echo ">>> Tests completed successfully!"
echo ""

# --- 5. Вывод статистики ---
echo "=========================================="
echo "Results Summary"
echo "=========================================="

# Подсчитываем количество успешных тестов
total_tests=$(tail -n +2 docs/results.csv | wc -l)
failed_tests=$(tail -n +2 docs/results.csv | grep -c "ERROR")
successful_tests=$((total_tests - failed_tests))

echo "Total tests run: $total_tests"
echo "Successful: $successful_tests"
echo "Failed: $failed_tests"
echo ""

# Показываем первые несколько строк результатов
echo "First 15 results:"
head -n 16 docs/results.csv | column -t -s','
echo ""

echo "Full results saved to: docs/results.csv"
echo ""

# --- 6. Финальная информация ---
echo "=========================================="
echo "Job completed successfully!"
echo "End Time: $(date)"
echo "=========================================="
echo ""
echo "Next steps:"
echo "1. Copy results to your local machine:"
echo "   scp $(whoami)@ant.apmath.spbu.ru:~/Task3/docs/results.csv ./docs/"
echo ""
echo "2. Generate plots locally:"
echo "   cd docs"
echo "   python plot_results.py results.csv -o graphs/"