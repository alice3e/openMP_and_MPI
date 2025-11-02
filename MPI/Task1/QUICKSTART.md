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
scp -i ~/.ssh/pmpu-claster-key alice3e@ant.apmath.spbu.ru:~/Task1/docs/results.csv ./docs/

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

## Структура результатов

После выполнения у вас будут:
- `docs/results.csv` - таблица с результатами всех тестов
- `docs/graphs/` - графики производительности (создаются локально)
- `slurm-*.out` - лог выполнения задачи на кластере

## Что делать если что-то пошло не так

1. **Задача не запускается:**
   - Проверьте `cat slurm-*.err`
   - Убедитесь что модули загружены: `module list`

2. **Ошибка компиляции:**
   - Проверьте что установлен `module load openmpi gcc/9 make`
   - Попробуйте `make clean && make`

3. **Программа падает:**
   - Проверьте размер данных
   - Попробуйте запустить с меньшим количеством процессов
   - Используйте интерактивный режим для отладки

4. **Нет результатов:**
   - Проверьте что задача завершилась: `squeue -u $USER`
   - Посмотрите логи: `cat slurm-*.out`

## Дополнительная информация

Подробная документация: [`docs/README.md`](docs/README.md)