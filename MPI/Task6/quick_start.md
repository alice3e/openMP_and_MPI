# Быстрый старт - MPI Task 6

## Шаг 1: Копирование на кластер

```bash
# На вашем компьютере
cd MPI
scp -i ~/.ssh/pmpu-claster-key -r Task6 alice3e@ant.apmath.spbu.ru:~/
```

## Шаг 2: Запуск на кластере

```bash
# Подключаемся к кластеру
ssh -i ~/.ssh/pmpu-claster-key alice3e@ant.apmath.spbu.ru

# Переходим в директорию проекта
cd ~/Task6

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
cd MPI/Task6

# Копируем результаты с кластера
scp -i ~/.ssh/pmpu-claster-key alice3e@ant.apmath.spbu.ru:~/Task6/docs/results.csv ./docs/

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

# Интерактивный запуск для отладки (4 процесса)
srun -p gnu -n 4 ./bin/task6_comm_modes standard 100

# Тестирование разных режимов
srun -p gnu -n 4 ./bin/task6_comm_modes synchronous 100
srun -p gnu -n 4 ./bin/task6_comm_modes ready 100
srun -p gnu -n 4 ./bin/task6_comm_modes buffered 100
```

## Описание режимов передачи данных

- **standard** - Стандартный режим (MPI_Send/MPI_Recv)
- **synchronous** - Синхронный режим (MPI_Ssend) - блокируется до начала приема
- **ready** - Режим по готовности (MPI_Rsend) - требует готовности приемника
- **buffered** - Буферизованный режим (MPI_Bsend) - использует пользовательский буфер