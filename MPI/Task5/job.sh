#!/bin/bash

# ==============================================================================
# job.sh - SLURM скрипт для запуска MPI тестов на кластере (Task 5)
#
# Этот скрипт:
# 1. Загружает необходимые модули (OpenMPI, GCC)
# 2. Компилирует MPI программу
# 3. Запускает все тесты через run_tests_mpi.sh
# 4. Сохраняет результаты в docs/results.csv
#
# Task 5: Исследование баланса вычислений и коммуникаций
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

#SBATCH --job-name=mpi_task5         # Имя задачи
#SBATCH --output=slurm-%j.out        # Файл для stdout (%j = job ID)
#SBATCH --error=slurm-%j.err         # Файл для stderr
#SBATCH --time=06:00:00              # Максимальное время выполнения
#SBATCH --nodes=8                    # Количество узлов
#SBATCH --ntasks=64                  # Максимальное количество задач (процессов)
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

# --- 2. Компиляция программы ---
echo ">>> Compiling MPI program..."
make clean
make

if [ $? -ne 0 ]; then
    echo "ERROR: Compilation failed!"
    exit 1
fi

echo "Compilation successful."
echo ""

# --- 3. Создание директорий ---
echo ">>> Creating output directories..."
mkdir -p docs
mkdir -p bin

# --- 4. Запуск тестов ---
echo ">>> Running MPI tests..."
echo "This will test various computation/communication balance scenarios..."
echo ""
echo "Testing patterns: ring, alltoall, broadcast, reduce"
echo "Computation times: 0, 100, 500, 1000, 5000, 10000 microseconds"
echo "Message sizes: 128, 1024, 8192 doubles"
echo ""

# Запускаем тесты с 3 повторениями каждого
# Результаты сохраняются в docs/results.csv
./run_tests_mpi.sh \
    --binary-path ./bin/task5_compute_comm_balance \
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
echo "   scp $(whoami)@ant.apmath.spbu.ru:~/Task5/docs/results.csv ./docs/"
echo ""
echo "2. Generate plots locally:"
echo "   cd docs"
echo "   python plot_results.py results.csv -o graphs/"