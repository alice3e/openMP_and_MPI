#!/bin/bash

# ==============================================================================
# job.sh - SLURM скрипт для запуска MPI тестов на кластере
#
# Этот скрипт:
# 1. Загружает необходимые модули (OpenMPI, GCC, Python)
# 2. Генерирует тестовые данные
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

#SBATCH --job-name=mpi_task2         # Имя задачи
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

# --- 2. Генерация тестовых данных ---
echo ">>> Generating test data..."

# Создаем директорию data, если её нет
mkdir -p data

# Генерируем пары векторов разных размеров
# 10^5 элементов (~5 MB для двух векторов)
if [ ! -f data/vectors_1e5.txt ]; then
    echo "  Generating vectors_1e5.txt (2 vectors x 100,000 elements)..."
    ./data/generate_data.sh 100000 data/vectors_1e5.txt
fi

# 10^6 элементов (~45 MB для двух векторов)
if [ ! -f data/vectors_1e6.txt ]; then
    echo "  Generating vectors_1e6.txt (2 vectors x 1,000,000 elements)..."
    ./data/generate_data.sh 1000000 data/vectors_1e6.txt
fi

# 10^7 элементов (~450 MB для двух векторов)
if [ ! -f data/vectors_1e7.txt ]; then
    echo "  Generating vectors_1e7.txt (2 vectors x 10,000,000 elements)..."
    ./data/generate_data.sh 10000000 data/vectors_1e7.txt
fi

# 10^8 элементов (~4.4 GB для двух векторов)
# if [ ! -f data/vectors_1e8.txt ]; then
#     echo "  Generating vectors_1e8.txt (2 vectors x 100,000,000 elements)..."
#     ./data/generate_data.sh 100000000 data/vectors_1e8.txt
# fi

# 5*10^8 элементов (~9 GB для двух векторов)
if [ ! -f data/vector_1e8_x5.txt ]; then
    echo "  Generating vector_1e8_x5.txt (2 vectors x 500,000,000 elements)..."
    ./data/generate_data.sh 500000000 data/vector_1e8_x5.txt
fi

# 5*10^8 элементов
# if [ ! -f data/vector_1e8_x5.txt ]; then
#     echo "  Generating vector_1e8_x5.txt (2 vectors x 500,000,000 elements)..."
#     ./data/generate_data.sh 500000000 data/vector_1e8_x5.txt
# fi

# if [ ! -f data/vector_1e9.txt ]; then
#     echo "  Generating vector_1e9.txt (2 vectors x 1000,000,000 elements)..."
#     ./data/generate_data.sh 1000000000 data/vector_1e9.txt
# fi

echo "Test data generation completed."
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
    --binary-path ./bin/task2_vector_multiply \
    --data-dir ./data \
    --num-retries 3 \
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
failed_tests=$(tail -n +2 docs/results.csv | grep -c "ERROR\|FAILED")
successful_tests=$((total_tests - failed_tests))

echo "Total tests run: $total_tests"
echo "Successful: $successful_tests"
echo "Failed: $failed_tests"
echo ""

# Показываем первые несколько строк результатов
echo "First 10 results:"
head -n 11 docs/results.csv | column -t -s','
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
echo "   scp $(whoami)@ant.apmath.spbu.ru:~/Task1/docs/results.csv ./docs/"
echo ""
echo "2. Generate plots locally:"
echo "   cd docs"
echo "   python plot_results results.csv -o graphs/"