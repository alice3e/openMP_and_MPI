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

# Определяем топологии для тестирования
# Топология 1: процессы на одном узле (0-15)
TOPO_SAME_NODE="0 1 2 3"

# Топология 2: процессы на разных узлах (по 16 процессов на узел)
TOPO_DIFF_NODES="0 16 32 48"

# Топология 3: больше процессов на разных узлах
TOPO_MANY_NODES="0 16 32 48 64 80 96 112"

# Количество итераций для разных размеров сообщений
ITERATIONS_SMALL=10000  # Для маленьких сообщений
ITERATIONS_MEDIUM=1000  # Для средних сообщений
ITERATIONS_LARGE=100    # Для больших сообщений

# Генерируем конфигурации для разных размеров сообщений

# 1 байт (минимальное сообщение)
echo "  Generating config for 1 byte message..."
./data/generate_data.sh 1 "$TOPO_SAME_NODE" $ITERATIONS_SMALL data/config_1b_same_node.txt
./data/generate_data.sh 1 "$TOPO_DIFF_NODES" $ITERATIONS_SMALL data/config_1b_diff_nodes.txt

# 10 байт
echo "  Generating config for 10 bytes message..."
./data/generate_data.sh 10 "$TOPO_SAME_NODE" $ITERATIONS_SMALL data/config_10b_same_node.txt
./data/generate_data.sh 10 "$TOPO_DIFF_NODES" $ITERATIONS_SMALL data/config_10b_diff_nodes.txt

# 100 байт
echo "  Generating config for 100 bytes message..."
./data/generate_data.sh 100 "$TOPO_SAME_NODE" $ITERATIONS_SMALL data/config_100b_same_node.txt
./data/generate_data.sh 100 "$TOPO_DIFF_NODES" $ITERATIONS_SMALL data/config_100b_diff_nodes.txt

# 1 KB
echo "  Generating config for 1 KB message..."
./data/generate_data.sh 1000 "$TOPO_SAME_NODE" $ITERATIONS_MEDIUM data/config_1kb_same_node.txt
./data/generate_data.sh 1000 "$TOPO_DIFF_NODES" $ITERATIONS_MEDIUM data/config_1kb_diff_nodes.txt

# 10 KB
echo "  Generating config for 10 KB message..."
./data/generate_data.sh 10000 "$TOPO_SAME_NODE" $ITERATIONS_MEDIUM data/config_10kb_same_node.txt
./data/generate_data.sh 10000 "$TOPO_DIFF_NODES" $ITERATIONS_MEDIUM data/config_10kb_diff_nodes.txt

# 100 KB
echo "  Generating config for 100 KB message..."
./data/generate_data.sh 100000 "$TOPO_SAME_NODE" $ITERATIONS_MEDIUM data/config_100kb_same_node.txt
./data/generate_data.sh 100000 "$TOPO_DIFF_NODES" $ITERATIONS_MEDIUM data/config_100kb_diff_nodes.txt

# 1 MB
echo "  Generating config for 1 MB message..."
./data/generate_data.sh 1000000 "$TOPO_SAME_NODE" $ITERATIONS_LARGE data/config_1mb_same_node.txt
./data/generate_data.sh 1000000 "$TOPO_DIFF_NODES" $ITERATIONS_LARGE data/config_1mb_diff_nodes.txt

# 10 MB
echo "  Generating config for 10 MB message..."
./data/generate_data.sh 10000000 "$TOPO_SAME_NODE" $ITERATIONS_LARGE data/config_10mb_same_node.txt
./data/generate_data.sh 10000000 "$TOPO_DIFF_NODES" $ITERATIONS_LARGE data/config_10mb_diff_nodes.txt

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