# Быстрый старт - MPI Task 9

## Описание

Task 9 исследует коммуникаторы в MPI для организации процессов в прямоугольную решетку:
- **MPI_COMM_WORLD** - все процессы
- **Row Communicators** - процессы в одной строке
- **Column Communicators** - процессы в одном столбце

## Шаг 1: Копирование на кластер

```bash
# На вашем компьютере
cd MPI
scp -i ~/.ssh/pmpu-claster-key -r Task9 alice3e@ant.apmath.spbu.ru:~/
```

## Шаг 2: Запуск на кластере

```bash
# Подключаемся к кластеру
ssh -i ~/.ssh/pmpu-claster-key alice3e@ant.apmath.spbu.ru

# Переходим в директорию проекта
cd ~/Task9

# Отправляем задачу в очередь
sbatch job.sh

# Проверяем статус
squeue -u $USER

# После завершения смотрим результаты
cat slurm-*.out
head -20 docs/results.csv
```

## Шаг 3: Анализ результатов

```bash
# На вашем компьютере
cd MPI/Task9

# Копируем результаты с кластера
scp -i ~/.ssh/pmpu-claster-key alice3e@ant.apmath.spbu.ru:~/Task9/docs/results.csv ./docs/

# Создаем графики
cd docs
mkdir -p graphs
python plot_results.py results.csv -o graphs/

# Смотрим графики
open graphs/
```

## Локальное тестирование

```bash
# Компиляция
make clean
make

# Тест broadcast (16 процессов = 4x4 решетка, 1000 doubles, 100 итераций)
mpirun -np 16 ./bin/task9_grid_communicators broadcast 1000 100

# Тест reduce
mpirun -np 16 ./bin/task9_grid_communicators reduce 1000 100

# Тест allreduce
mpirun -np 16 ./bin/task9_grid_communicators allreduce 1000 100

# Тест alltoall
mpirun -np 16 ./bin/task9_grid_communicators alltoall 1000 100

# Сравнение всех операций
for op in broadcast reduce allreduce alltoall; do
    echo "Testing $op:"
    mpirun -np 9 ./bin/task9_grid_communicators $op 1000 50
done
```

## Полезные команды на кластере

```bash
# Проверить очередь
squeue -u $USER

# Отменить задачу
scancel <job_id>

# Посмотреть вывод задачи в реальном времени
tail -f slurm-*.out

# Посмотреть ошибки
tail -f slurm-*.err

# Проверить доступные узлы
sinfo

# Интерактивный запуск для отладки (16 процессов)
srun -p gnu -n 16 ./bin/task9_grid_communicators broadcast 100 10

# Проверить прогресс (результаты сохраняются инкрементально)
wc -l docs/results.csv
tail -20 docs/results.csv
```

## Параметры программы

```bash
./bin/task9_grid_communicators <operation> <data_size> <num_iterations>
```

- **operation**: `broadcast` | `reduce` | `allreduce` | `alltoall`
- **data_size**: размер данных в doubles (100, 1000, 10000)
- **num_iterations**: количество итераций для усреднения (обычно 100)

## Ожидаемые результаты

### Производительность (от быстрого к медленному)

**Для квадратных решеток (4x4, 5x5, 6x6):**
```
Row ≈ Col < World (время)
Row ≈ Col > World (speedup ~1.5-2x)
```

**Для прямоугольных решеток:**
```
Меньший коммуникатор быстрее
```

### Speedup

Ожидаемый speedup Row/Col относительно WORLD:
- Broadcast/Reduce: ~1.5-2x
- Allreduce: ~1.5-2x
- Alltoall: ~√p (для квадратной решетки)

## Структура результатов

CSV файл содержит:
```
binary_name,operation,data_size,num_processes,grid_rows,grid_cols,run_id,world_time,row_time,col_time
```

Пример:
```
task9_grid_communicators,broadcast,1000,16,4,4,1,0.001234,0.000678,0.000678
task9_grid_communicators,reduce,1000,16,4,4,1,0.001456,0.000789,0.000789
task9_grid_communicators,alltoall,1000,16,4,4,1,0.002345,0.000456,0.000456
```

## Графики

Скрипт `plot_results.py` создает:

1. **Для каждой операции и размера данных:**
   - График абсолютного времени для всех коммуникаторов
   - График speedup Row/Col относительно WORLD

2. **Сводный график:**
   - Все операции для заданного размера данных

## Troubleshooting

### Программа не компилируется
```bash
# Проверьте загрузку модулей
module list
module load openmpi gcc/9 make

# Пересоберите
make clean
make
```

### Тесты падают
```bash
# Проверьте количество процессов (используйте квадраты: 4, 9, 16, 25...)
mpirun -np 16 ./bin/task9_grid_communicators broadcast 100 10

# Проверьте логи
cat slurm-*.err
```

### Результаты не сохраняются
```bash
# Проверьте права на запись
ls -la docs/

# Создайте директорию вручную
mkdir -p docs

# Проверьте, что скрипт исполняемый
chmod +x run_tests_mpi.sh
```

### Графики не строятся
```bash
# Установите зависимости
pip install pandas matplotlib

# Проверьте формат CSV
head docs/results.csv

# Запустите с отладкой
python -u plot_results.py results.csv -o graphs/