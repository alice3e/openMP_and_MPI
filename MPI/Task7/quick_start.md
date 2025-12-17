# Быстрый старт - MPI Task 7

## Шаг 1: Копирование на кластер

```bash
# На вашем компьютере
cd MPI
scp -i ~/.ssh/pmpu-claster-key -r Task7 alice3e@ant.apmath.spbu.ru:~/
```

## Шаг 2: Запуск на кластере

```bash
# Подключаемся к кластеру
ssh -i ~/.ssh/pmpu-claster-key alice3e@ant.apmath.spbu.ru

# Переходим в директорию проекта
cd ~/Task7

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
cd MPI/Task7

# Копируем результаты с кластера
scp -i ~/.ssh/pmpu-claster-key alice3e@ant.apmath.spbu.ru:~/Task7/docs/results.csv ./docs/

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
# Блокирующий режим
srun -p gnu -n 4 ./bin/task7_nonblocking blocking ring 1000 1024 100

# Неблокирующий режим
srun -p gnu -n 4 ./bin/task7_nonblocking nonblocking ring 1000 1024 100

# Сравнение разных паттернов
srun -p gnu -n 8 ./bin/task7_nonblocking nonblocking alltoall 5000 1024 100
srun -p gnu -n 8 ./bin/task7_nonblocking nonblocking broadcast 5000 1024 100
srun -p gnu -n 8 ./bin/task7_nonblocking nonblocking reduce 5000 1024 100
```

## Описание параметров

- **mode**: Режим выполнения
  - `blocking` - блокирующие операции (последовательно)
  - `nonblocking` - неблокирующие операции (с совмещением)

- **pattern**: Паттерн коммуникации
  - `ring` - кольцевая топология
  - `alltoall` - все-всем
  - `broadcast` - широковещательная рассылка
  - `reduce` - редукция

- **compute_us**: Время вычислений в микросекундах (0-10000)
- **message_size**: Размер сообщения в doubles (128, 1024, 8192)
- **num_iterations**: Количество итераций (обычно 100)

## Анализ эффективности совмещения

Программа выводит 4 значения:
1. **total_time** - общее время выполнения
2. **comm_time** - время коммуникаций (измеренное отдельно)
3. **comp_time** - время вычислений (измеренное отдельно)
4. **overlap_efficiency** - эффективность совмещения в процентах

Эффективность совмещения показывает, насколько успешно удалось совместить вычисления и коммуникации:
- 0% - нет совмещения (как в блокирующем режиме)
- 100% - полное совмещение (идеальный случай)