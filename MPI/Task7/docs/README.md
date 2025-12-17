# Task 7: Неблокирующие операции передачи данных

## Описание задачи

Реализация программы с использованием неблокирующих операций передачи данных (MPI_Isend/MPI_Irecv) для оценки необходимого количества вычислительных операций для полного совмещения передачи данных и вычислений.

## Теоретическая основа

### Блокирующие vs Неблокирующие операции

#### Блокирующие операции - Последовательное выполнение

```
Временная диаграмма:

Процесс 0:  |--Send--|  |--Compute--|
Процесс 1:  |--Recv--|  |--Compute--|
            
            ↑         ↑
            Ожидание  Начало вычислений
            
Общее время = T_comm + T_compute
```

**Характеристики:**
- Простая модель программирования
- Последовательное выполнение
- Процессор простаивает во время коммуникации
- Неэффективное использование ресурсов

#### Неблокирующие операции - Параллельное выполнение

```
Временная диаграмма:

Процесс 0:  |Isend|--Compute--|Wait|
            ↓                  ↑
            Инициация          Завершение
            
Процесс 1:  |Irecv|--Compute--|Wait|

Коммуникация: |--------передача данных--------|

Общее время = max(T_comm, T_compute) + T_overhead
```

**Характеристики:**
- Сложнее программировать
- Параллельное выполнение
- Процессор работает во время коммуникации
- Эффективное использование ресурсов

### Математическая модель совмещения

#### Идеальный случай (полное совмещение)

```
T_total = max(T_comm, T_compute)
```

**Условие:** T_compute ≥ T_comm

**Выигрыш:**
```
Speedup = (T_comm + T_compute) / max(T_comm, T_compute)
        = (T_comm + T_compute) / T_compute  (если T_compute > T_comm)
        = 1 + T_comm/T_compute
```

#### Реальный случай (с накладными расходами)

```
T_total = max(T_comm, T_compute) + T_overhead
```

где:
- `T_overhead` - время на управление запросами (MPI_Wait, проверки)
- Обычно T_overhead ≈ 1-5 μs

#### Частичное совмещение

```
T_total = T_comm + T_compute - T_overlap
```

где `T_overlap` - время фактического совмещения:
```
T_overlap = min(T_comm, T_compute)
```

### Метрика эффективности совмещения

```
Overlap Efficiency = T_overlap / (T_comm + T_compute) × 100%
                   = (T_comm + T_compute - T_total) / (T_comm + T_compute) × 100%
```

**Интерпретация:**
- **0%** - нет совмещения (последовательное выполнение)
- **50%** - половина времени совмещена
- **100%** - полное совмещение (идеальный случай)

**Пример расчета:**
```
T_comm = 100 μs
T_compute = 150 μs
T_total = 160 μs (измеренное)

T_overlap = 100 + 150 - 160 = 90 μs
Efficiency = 90 / 250 × 100% = 36%
```

## Неблокирующие операции MPI - Детальный анализ

### MPI_Isend - Неблокирующая отправка

```cpp
MPI_Request request;
MPI_Isend(
    buf,        // буфер данных
    count,      // количество элементов
    datatype,   // тип данных
    dest,       // процесс-получатель
    tag,        // тег сообщения
    comm,       // коммуникатор
    &request    // дескриптор запроса
);
```

**Семантика:**
1. Инициирует отправку данных
2. Немедленно возвращает управление
3. Возвращает `request` - дескриптор для отслеживания

**Внутренняя работа:**
```
1. Регистрация запроса в MPI
2. Копирование метаданных (адрес, размер, получатель)
3. Инициация передачи (если возможно)
4. Возврат управления приложению
```

**ВАЖНО:** Буфер `buf` нельзя изменять до завершения операции!

### MPI_Irecv - Неблокирующий прием

```cpp
MPI_Request request;
MPI_Irecv(
    buf,        // буфер для данных
    count,      // максимальное количество элементов
    datatype,   // тип данных
    source,     // процесс-отправитель
    tag,        // тег сообщения
    comm,       // коммуникатор
    &request    // дескриптор запроса
);
```

**Семантика:**
1. Регистрирует намерение получить данные
2. Немедленно возвращает управление
3. Данные будут записаны в `buf` асинхронно

**Внутренняя работа:**
```
1. Регистрация запроса в MPI
2. Резервирование буфера
3. Ожидание прихода данных (в фоне)
4. Возврат управления приложению
```

**ВАЖНО:** Буфер `buf` нельзя читать до завершения операции!

### MPI_Wait - Ожидание завершения

```cpp
MPI_Status status;
MPI_Wait(&request, &status);
```

**Семантика:**
- Блокируется до завершения операции
- После возврата буфер можно безопасно использовать
- `request` становится `MPI_REQUEST_NULL`

**Внутренняя работа:**
```
1. Проверка статуса запроса
2. Если не завершен:
   a. Ожидание (активное или пассивное)
   b. Возможно, помощь в передаче данных
3. Освобождение ресурсов
4. Заполнение status
```

### MPI_Waitall - Ожидание нескольких операций

```cpp
MPI_Request requests[N];
MPI_Status statuses[N];
MPI_Waitall(N, requests, statuses);
```

**Семантика:**
- Ждет завершения ВСЕХ операций
- Эффективнее чем N вызовов MPI_Wait
- Все запросы становятся `MPI_REQUEST_NULL`

**Оптимизация:**
```
// Неэффективно:
for (int i = 0; i < N; i++) {
    MPI_Wait(&requests[i], &statuses[i]);
}

// Эффективно:
MPI_Waitall(N, requests, statuses);
```

### MPI_Test - Проверка без блокировки

```cpp
int flag;
MPI_Status status;
MPI_Test(&request, &flag, &status);
```

**Семантика:**
- Проверяет статус без блокировки
- `flag = 1` если завершено, `0` если нет
- Полезно для polling

**Использование:**
```cpp
MPI_Isend(..., &request);

// Делаем полезную работу
while (more_work_to_do) {
    do_some_work();
    
    // Периодически проверяем
    int flag;
    MPI_Test(&request, &flag, MPI_STATUS_IGNORE);
    if (flag) break;
}

// Гарантируем завершение
MPI_Wait(&request, MPI_STATUS_IGNORE);
```

## Паттерны использования неблокирующих операций

### Паттерн 1: Простое совмещение

```cpp
// Инициируем коммуникацию
MPI_Request req_send, req_recv;
MPI_Isend(send_buf, n, MPI_DOUBLE, dest, 0, comm, &req_send);
MPI_Irecv(recv_buf, n, MPI_DOUBLE, src, 0, comm, &req_recv);

// Выполняем независимые вычисления
compute_workload(compute_time);

// Ждем завершения коммуникации
MPI_Request reqs[2] = {req_send, req_recv};
MPI_Waitall(2, reqs, MPI_STATUSES_IGNORE);

// Теперь можем использовать recv_buf
process_received_data(recv_buf);
```

**Эффективность:** Зависит от соотношения T_compute / T_comm

### Паттерн 2: Pipeline обработка

```cpp
// Инициируем прием следующего блока
MPI_Irecv(next_buf, n, MPI_DOUBLE, src, 0, comm, &req_recv);

while (has_more_data) {
    // Обрабатываем текущий блок
    process(current_buf);
    
    // Ждем следующий блок
    MPI_Wait(&req_recv, MPI_STATUS_IGNORE);
    
    // Меняем буферы
    swap(current_buf, next_buf);
    
    // Инициируем прием еще одного блока
    if (has_more_data) {
        MPI_Irecv(next_buf, n, MPI_DOUBLE, src, 0, comm, &req_recv);
    }
}
```

**Преимущество:** Непрерывная обработка данных

### Паттерн 3: Множественные коммуникации

```cpp
const int N = 10;
MPI_Request requests[N];

// Инициируем все отправки
for (int i = 0; i < N; i++) {
    MPI_Isend(bufs[i], size, MPI_DOUBLE, dests[i], i, comm, &requests[i]);
}

// Выполняем вычисления
compute_workload(compute_time);

// Ждем завершения всех отправок
MPI_Waitall(N, requests, MPI_STATUSES_IGNORE);
```

**Преимущество:** Параллельная инициация всех коммуникаций

## Реализация в задаче

### Блокирующий режим (baseline)

```cpp
void blocking_ring_communication(...) {
    for (int iter = 0; iter < num_iterations; iter++) {
        // Сначала вычисления
        compute_workload(compute_us);
        
        // Потом коммуникация
        MPI_Sendrecv(
            send_buf, size, MPI_DOUBLE, next, 0,
            recv_buf, size, MPI_DOUBLE, prev, 0,
            MPI_COMM_WORLD, MPI_STATUS_IGNORE
        );
        
        // Обработка полученных данных
        update_buffers(send_buf, recv_buf);
    }
}
```

**Время выполнения:**
```
T_blocking = N × (T_compute + T_comm)
```

### Неблокирующий режим (optimized)

```cpp
void nonblocking_ring_communication(...) {
    for (int iter = 0; iter < num_iterations; iter++) {
        MPI_Request reqs[2];
        
        // Инициируем коммуникацию
        MPI_Irecv(recv_buf, size, MPI_DOUBLE, prev, 0, 
                  MPI_COMM_WORLD, &reqs[0]);
        MPI_Isend(send_buf, size, MPI_DOUBLE, next, 0, 
                  MPI_COMM_WORLD, &reqs[1]);
        
        // Вычисления во время передачи данных
        compute_workload(compute_us);
        
        // Ждем завершения коммуникации
        MPI_Waitall(2, reqs, MPI_STATUSES_IGNORE);
        
        // Обработка полученных данных
        update_buffers(send_buf, recv_buf);
    }
}
```

**Время выполнения:**
```
T_nonblocking = N × max(T_compute, T_comm)  (в идеале)
```

### Измерение компонентов времени

Программа измеряет три компонента отдельно:

#### 1. Только коммуникация
```cpp
double comm_start = MPI_Wtime();
for (int iter = 0; iter < N; iter++) {
    MPI_Sendrecv(...);
}
double comm_time = MPI_Wtime() - comm_start;
```

#### 2. Только вычисления
```cpp
double comp_start = MPI_Wtime();
for (int iter = 0; iter < N; iter++) {
    compute_workload(compute_us);
}
double comp_time = MPI_Wtime() - comp_start;
```

#### 3. Совмещенное выполнение
```cpp
double total_start = MPI_Wtime();
for (int iter = 0; iter < N; iter++) {
    MPI_Isend(...);
    MPI_Irecv(...);
    compute_workload(compute_us);
    MPI_Waitall(...);
}
double total_time = MPI_Wtime() - total_start;
```

#### Вычисление эффективности
```cpp
double overlap = comm_time + comp_time - total_time;
double efficiency = (overlap / (comm_time + comp_time)) * 100.0;
```

## Критический объем вычислений

### Определение

**Критический объем** - минимальное время вычислений для полного скрытия коммуникаций:

```
T_compute_critical = T_comm
```

### Три режима работы

#### Режим 1: T_compute < T_comm (недостаточно вычислений)

```
Временная диаграмма:

Comm:  |----------передача данных----------|
Comp:  |--вычисления--|
Wait:                  |------ожидание------|

T_total = T_comm
Efficiency = T_compute / T_comm × 100%
```

**Проблема:** Процессор простаивает в Wait

#### Режим 2: T_compute ≈ T_comm (оптимальный баланс)

```
Временная диаграмма:

Comm:  |----------передача данных----------|
Comp:  |----------вычисления--------------|
Wait:                                     |✓|

T_total ≈ T_comm ≈ T_compute
Efficiency ≈ 100%
```

**Идеально:** Полное совмещение

#### Режим 3: T_compute > T_comm (избыток вычислений)

```
Временная диаграмма:

Comm:  |----передача----|
Comp:  |----------вычисления--------------|
Wait:                   |✓|

T_total = T_compute
Efficiency = T_comm / T_compute × 100%
```

**Результат:** Коммуникация полностью скрыта, но эффективность падает

### Оптимальная стратегия

```
T_compute_optimal = T_comm × (1 + ε)
```

где ε ≈ 0.1-0.2 (запас на накладные расходы)

## Факторы, влияющие на эффективность

### 1. Архитектура системы

**Shared Memory (один узел):**
- T_comm очень мало (< 1 μs)
- Сложно достичь высокой эффективности
- Нужно много вычислений

**InfiniBand (между узлами):**
- T_comm умеренное (1-10 μs)
- Хорошие возможности для совмещения
- Реалистичный баланс

**Ethernet (между узлами):**
- T_comm большое (10-100 μs)
- Легко достичь высокой эффективности
- Даже малые вычисления помогают

### 2. Размер сообщений

**Малые сообщения (< 1KB):**
- Доминирует латентность
- T_comm ≈ α (константа)
- Сложно совместить

**Средние сообщения (1KB - 1MB):**
- Баланс латентности и пропускной способности
- T_comm = α + β×n
- Хорошие возможности

**Большие сообщения (> 1MB):**
- Доминирует пропускная способность
- T_comm ≈ β×n (линейно)
- Легко совместить

### 3. Паттерн коммуникации

**Ring (O(p)):**
- Простая топология
- Предсказуемое время
- Хорошо совмещается

**All-to-All (O(p²)):**
- Сложная топология
- Конкуренция за сеть
- Сложно совместить

**Broadcast/Reduce (O(log p)):**
- Оптимизированные операции
- Зависит от реализации MPI
- Средняя эффективность

## Формат результатов

```csv
binary_name,mode,pattern,compute_us,message_size,num_processes,run_id,total_time,comm_time,comp_time,overlap_efficiency
task7_nonblocking,blocking,ring,1000,1024,4,1,0.125,0.050,0.075,0.0
task7_nonblocking,nonblocking,ring,1000,1024,4,1,0.080,0.050,0.075,36.0
```

## Практические рекомендации

### Когда использовать неблокирующие операции

**✓ Используйте когда:**
1. T_compute ≥ 0.5 × T_comm
2. Вычисления независимы от передаваемых данных
3. Критична производительность
4. Можете управлять сложностью кода

**✗ Не используйте когда:**
1. T_compute << T_comm (нет выигрыша)
2. Вычисления зависят от данных
3. Простота кода важнее производительности
4. Отладка и прототипирование

### Оптимизация совмещения

**1. Увеличьте гранулярность:**
```cpp
// Плохо: много малых сообщений
for (int i = 0; i < N; i++) {
    MPI_Isend(small_buf[i], ...);
}

// Хорошо: одно большое сообщение
MPI_Isend(large_buf, N * size, ...);
```

**2. Используйте несколько буферов:**
```cpp
// Double buffering
while (has_data) {
    MPI_Irecv(next_buf, ...);
    process(current_buf);
    MPI_Wait(...);
    swap(current_buf, next_buf);
}
```

**3. Балансируйте вычисления:**
```cpp
// Разбейте вычисления на части
MPI_Isend(...);
MPI_Irecv(...);

compute_part1();  // Независимая часть
MPI_Waitall(...);
compute_part2();  // Зависимая часть
```

## Дополнительные материалы

- [MPI Non-blocking Communication](https://www.mpi-forum.org/docs/mpi-3.1/mpi31-report/node47.htm)
- [Overlapping Communication and Computation](https://www.mcs.anl.gov/research/projects/mpi/tutorial/gropp/node37.html)
- [Performance Analysis of Non-blocking MPI](https://ieeexplore.ieee.org/document/1420158)