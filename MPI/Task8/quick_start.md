# Быстрый старт - MPI Task 8

## Описание

Task 8 сравнивает три метода передачи производных типов данных в MPI:
- **struct** - производные типы данных (MPI_Type_create_struct)
- **pack** - упаковка/распаковка (MPI_Pack/MPI_Unpack)
- **separate** - отправка отдельных полей (baseline)

## Шаг 1: Копирование на кластер

```bash
# На вашем компьютере
cd MPI
scp -i ~/.ssh/pmpu-claster-key -r Task8 alice3e@ant.apmath.spbu.ru:~/
```

## Шаг 2: Запуск на кластере

```bash
# Подключаемся к кластеру
ssh -i ~/.ssh/pmpu-claster-key alice3e@ant.apmath.spbu.ru

# Переходим в директорию проекта
cd ~/Task8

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
cd MPI/Task8

# Копируем результаты с кластера
scp -i ~/.ssh/pmpu-claster-key alice3e@ant.apmath.spbu.ru:~/Task8/docs/results.csv ./docs/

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

# Тест с производными типами (2 процесса, 1000 структур, 100 итераций)
mpirun -np 2 ./bin/task8_derived_types struct 1000 100

# Тест с упаковкой/распаковкой
mpirun -np 2 ./bin/task8_derived_types pack 1000 100

# Тест с отдельными полями
mpirun -np 2 ./bin/task8_derived_types separate 1000 100

# Сравнение всех методов
for method in struct pack separate; do
    echo "Testing $method:"
    mpirun -np 4 ./bin/task8_derived_types $method 10000 50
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

# Интерактивный запуск для отладки (2 процесса)
srun -p gnu -n 2 ./bin/task8_derived_types struct 100 10

# Проверить прогресс (результаты сохраняются инкрементально)
wc -l docs/results.csv
tail -20 docs/results.csv
```

## Параметры программы

```bash
./bin/task8_derived_types <method> <num_structs> <num_iterations>
```

- **method**: `struct` | `pack` | `separate`
- **num_structs**: количество структур для передачи (100, 1000, 10000, 100000)
- **num_iterations**: количество итераций для усреднения (обычно 100)

## Ожидаемые результаты

### Производительность (от быстрого к медленному)

**Малые данные (100-1000 структур):**
```
struct ≈ pack > separate
```

**Средние данные (10000 структур):**
```
struct > pack > separate
```

**Большие данные (100000 структур):**
```
struct >> pack > separate
```

### Speedup

Ожидаемый speedup метода `struct` относительно `separate`:
- 100 структур: ~1.5-2.5x
- 1000 структур: ~2.0-4.0x
- 10000 структур: ~2.5-5.0x
- 100000 структур: ~3.0-6.0x

## Структура результатов

CSV файл содержит:
```
binary_name,method,num_structs,num_processes,run_id,total_time,avg_time
```

Пример:
```
task8_derived_types,struct,1000,4,1,0.123456,0.001234
task8_derived_types,pack,1000,4,1,0.234567,0.002345
task8_derived_types,separate,1000,4,1,0.345678,0.003456
```

## Графики

Скрипт `plot_results.py` создает:

1. **Для каждого размера данных:**
   - График абсолютного времени vs количество процессов
   - График относительной производительности (speedup vs baseline)

2. **Сводный график:**
   - Масштабируемость всех методов для всех размеров данных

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
# Проверьте количество процессов (минимум 2)
mpirun -np 2 ./bin/task8_derived_types struct 100 10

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