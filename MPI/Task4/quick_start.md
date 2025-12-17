# Быстрый старт - MPI Task 4

## Шаг 1: Копирование на кластер

```bash
# На вашем компьютере
cd MPI
scp -P 12345 -i ~/.ssh/pmpu-claster-key -r Task4 alice3e@cmmshq.ru:~/
```

## Шаг 2: Запуск на кластере

```bash
# Подключаемся к кластеру
ssh -p 12345 -i ~/.ssh/pmpu-claster-key alice3e@cmmshq.ru

# Переходим в директорию проекта
cd ~/Task4

# Делаем скрипты исполняемыми
chmod +x run_tests_mpi.sh job.sh

# Отправляем задачу в очередь
sbatch job.sh

# Проверяем статус
squeue -u $USER

# После завершения смотрим результаты
cat slurm-*.out
cat docs/results.csv
```

## Шаг 3: Анализ результатов

```bash
# На вашем компьютере
cd MPI/Task4

# Копируем результаты с кластера
scp -i ~/.ssh/pmpu-claster-key alice3e@cmmshq.ru:~/Task4/docs/results.csv ./docs/

# Создаем графики
cd docs
mkdir -p graphs
python plot_results.py results.csv -o graphs/

# Смотрим графики
open graphs/
```

## Полезные команды на кластере

```bash
# Проверить очередь
squeue -u $USER

# Отменить задачу
scancel <job_id>

# Посмотреть вывод задачи в реальном времени
tail -f slurm-*.out

# Проверить доступные узлы
sinfo

# Интерактивный запуск для отладки
# Ленточный алгоритм (4 процесса, матрица 100x100)
srun -p gnu -n 4 ./bin/task4_matrix_multiply stripe 100

# Алгоритм Фокса (4 процесса = 2x2 сетка, матрица 100x100)
srun -p gnu -n 4 ./bin/task4_matrix_multiply fox 100

# Алгоритм Фокса (16 процессов = 4x4 сетка, матрица 400x400)
srun -p gnu -n 16 ./bin/task4_matrix_multiply fox 400
```

## Особенности Task 4

1. **Генерация данных в памяти**: В отличие от Task1 и Task2, данные не читаются из файлов, а генерируются непосредственно в памяти программы.

2. **Два алгоритма**:
   - `stripe` - простейший ленточный алгоритм (работает с любым числом процессов)
   - `fox` - алгоритм Фокса (требует квадратное число процессов: 1, 4, 9, 16, 25, ...)

3. **Параметры запуска**:
   ```bash
   mpirun -np <N> ./bin/task4_matrix_multiply <algorithm> <matrix_size> [seed]
   ```
   - `algorithm`: "stripe" или "fox"
   - `matrix_size`: размер квадратной матрицы (N x N)
   - `seed`: (опционально) seed для генератора случайных чисел

4. **Требования для алгоритма Фокса**:
   - Число процессов должно быть полным квадратом (4, 9, 16, 25, 36, 49, 64, 81, 100, 121, ...)
   - Размер матрицы должен делиться на sqrt(число_процессов)
   - Например: для 16 процессов (4x4 сетка) размер матрицы должен делиться на 4

## Примеры использования

```bash
# Компиляция
make

# Ленточный алгоритм
mpirun -np 8 ./bin/task4_matrix_multiply stripe 200

# Алгоритм Фокса (9 процессов = 3x3 сетка)
mpirun -np 9 ./bin/task4_matrix_multiply fox 300

# С указанием seed
mpirun -np 4 ./bin/task4_matrix_multiply stripe 100 12345