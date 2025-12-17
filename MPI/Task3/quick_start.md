# Быстрый старт - MPI Task 1

## Шаг 1: Копирование на кластер

```bash
# На вашем компьютере
cd MPI
scp -i ~/.ssh/pmpu-claster-key -r Task1 alice3e@ant.apmath.spbu.ru:~/
```

## Шаг 2: Запуск на кластере

```bash
# Подключаемся к кластеру
scp -i ~/.ssh/pmpu-claster-key alice3e@ant.apmath.spbu.ru

# Переходим в директорию проекта
cd ~/Task1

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
cd MPI/Task1

# Копируем результаты с кластера
scp -P 12345 -i ~/.ssh/pmpu-claster-key alice3e@ant.apmath.spbu.ru:~/Task1/docs/results.csv ./docs/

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

# Сгенерировать тестовые данные вручную
./data/generate_data.sh 100000 data/vector_1e5.txt

# Интерактивный запуск для отладки (4 процесса)
srun -p gnu -n 4 ./bin/task1_min_vector ./data/vector_1e5.txt
```
