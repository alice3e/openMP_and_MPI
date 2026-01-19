# Task 8: Производные типы данных MPI

## Описание задачи

Эта задача исследует три различных метода передачи структурированных данных в MPI:

1. **Производные типы данных** (`MPI_Type_create_struct`) - создание пользовательских типов данных
2. **Упаковка/распаковка** (`MPI_Pack`/`MPI_Unpack`) - ручная сериализация данных
3. **Отправка отдельных полей** (baseline) - передача каждого поля структуры отдельно

Цель - сравнить производительность этих методов и понять, когда какой подход эффективнее.

---

## Теория

### 1. Проблема передачи структурированных данных

В реальных приложениях часто требуется передавать сложные структуры данных:

```cpp
struct Particle {
    int id;              // 4 байта
    double position[3];  // 24 байта
    double velocity[3];  // 24 байта
    float mass;          // 4 байта
    char type;           // 1 байт
    // Итого: 57 байт данных (+ padding для выравнивания)
};
```

**Проблемы при передаче:**
- Структуры содержат поля разных типов
- Компилятор добавляет padding для выравнивания
- Прямая передача `sizeof(Particle)` байт может не работать на разных архитектурах
- Нужна эффективная сериализация/десериализация

### 2. Метод 1: Производные типы данных (MPI_Type_create_struct)

#### Концепция

MPI позволяет создавать **производные типы данных** (derived datatypes), которые описывают структуру данных на уровне MPI. После создания такой тип можно использовать в любых MPI операциях как встроенный тип.

#### Создание производного типа

```cpp
MPI_Datatype create_particle_type() {
    MPI_Datatype particle_type;
    
    // 1. Определяем количество блоков
    const int count = 5;
    
    // 2. Количество элементов в каждом блоке
    int blocklengths[count] = {1, 3, 3, 1, 1};
    
    // 3. Типы данных каждого блока
    MPI_Datatype types[count] = {
        MPI_INT,      // id
        MPI_DOUBLE,   // position[3]
        MPI_DOUBLE,   // velocity[3]
        MPI_FLOAT,    // mass
        MPI_CHAR      // type
    };
    
    // 4. Вычисляем смещения полей
    MPI_Aint displacements[count];
    Particle dummy;
    MPI_Aint base_address;
    MPI_Get_address(&dummy, &base_address);
    MPI_Get_address(&dummy.id, &displacements[0]);
    MPI_Get_address(&dummy.position, &displacements[1]);
    MPI_Get_address(&dummy.velocity, &displacements[2]);
    MPI_Get_address(&dummy.mass, &displacements[3]);
    MPI_Get_address(&dummy.type, &displacements[4]);
    
    // Преобразуем в относительные смещения
    for (int i = 0; i < count; i++) {
        displacements[i] = MPI_Aint_diff(displacements[i], base_address);
    }
    
    // 5. Создаем и регистрируем тип
    MPI_Type_create_struct(count, blocklengths, displacements, types, &particle_type);
    MPI_Type_commit(&particle_type);
    
    return particle_type;
}
```

#### Использование

```cpp
MPI_Datatype particle_type = create_particle_type();

// Отправка массива структур одной операцией
MPI_Send(particles.data(), num_particles, particle_type, dest, tag, comm);

// Прием
MPI_Recv(particles.data(), num_particles, particle_type, source, tag, comm, status);

// Освобождение ресурсов
MPI_Type_free(&particle_type);
```

#### Преимущества

1. **Портабельность** - MPI автоматически учитывает различия в представлении данных
2. **Производительность** - один вызов MPI вместо нескольких
3. **Удобство** - код становится чище и понятнее
4. **Оптимизация** - MPI может оптимизировать передачу (zero-copy, RDMA)

#### Недостатки

1. **Сложность создания** - требуется точно указать смещения
2. **Overhead создания** - создание типа занимает время
3. **Память** - MPI хранит метаданные о типе

### 3. Метод 2: Упаковка/распаковка (MPI_Pack/MPI_Unpack)

#### Концепция

MPI предоставляет функции для **ручной сериализации** данных в непрерывный буфер. Это дает полный контроль над форматом данных.

#### Вычисление размера буфера

```cpp
int pack_size = 0;
int position;

// Размер для одной структуры
MPI_Pack_size(1, MPI_INT, comm, &position);      // id
pack_size += position;
MPI_Pack_size(3, MPI_DOUBLE, comm, &position);   // position[3]
pack_size += position;
MPI_Pack_size(3, MPI_DOUBLE, comm, &position);   // velocity[3]
pack_size += position;
MPI_Pack_size(1, MPI_FLOAT, comm, &position);    // mass
pack_size += position;
MPI_Pack_size(1, MPI_CHAR, comm, &position);     // type
pack_size += position;

// Для массива структур
pack_size *= num_particles;
```

#### Упаковка данных

```cpp
vector<char> buffer(pack_size);
int position = 0;

for (int i = 0; i < num_particles; i++) {
    MPI_Pack(&particles[i].id, 1, MPI_INT, 
             buffer.data(), pack_size, &position, comm);
    MPI_Pack(particles[i].position, 3, MPI_DOUBLE, 
             buffer.data(), pack_size, &position, comm);
    MPI_Pack(particles[i].velocity, 3, MPI_DOUBLE, 
             buffer.data(), pack_size, &position, comm);
    MPI_Pack(&particles[i].mass, 1, MPI_FLOAT, 
             buffer.data(), pack_size, &position, comm);
    MPI_Pack(&particles[i].type, 1, MPI_CHAR, 
             buffer.data(), pack_size, &position, comm);
}

// Отправка упакованных данных
MPI_Send(buffer.data(), position, MPI_PACKED, dest, tag, comm);
```

#### Распаковка данных

```cpp
MPI_Recv(buffer.data(), pack_size, MPI_PACKED, source, tag, comm, status);

int position = 0;
for (int i = 0; i < num_particles; i++) {
    MPI_Unpack(buffer.data(), pack_size, &position, 
               &particles[i].id, 1, MPI_INT, comm);
    MPI_Unpack(buffer.data(), pack_size, &position, 
               particles[i].position, 3, MPI_DOUBLE, comm);
    MPI_Unpack(buffer.data(), pack_size, &position, 
               particles[i].velocity, 3, MPI_DOUBLE, comm);
    MPI_Unpack(buffer.data(), pack_size, &position, 
               &particles[i].mass, 1, MPI_FLOAT, comm);
    MPI_Unpack(buffer.data(), pack_size, &position, 
               &particles[i].type, 1, MPI_CHAR, comm);
}
```

#### Преимущества

1. **Гибкость** - полный контроль над форматом данных
2. **Условная упаковка** - можно упаковывать только нужные поля
3. **Совместимость** - можно создать кросс-платформенный формат
4. **Версионирование** - легко добавлять новые поля

#### Недостатки

1. **Overhead упаковки/распаковки** - дополнительное копирование данных
2. **Сложность кода** - много повторяющегося кода
3. **Ошибки** - легко ошибиться в порядке полей
4. **Память** - требуется дополнительный буфер

### 4. Метод 3: Отправка отдельных полей (Baseline)

#### Концепция

Самый простой подход - разбить структуру на отдельные массивы и отправить каждое поле отдельным сообщением.

#### Реализация

```cpp
// Создаем отдельные массивы для каждого поля
vector<int> ids(num_particles);
vector<double> positions(num_particles * 3);
vector<double> velocities(num_particles * 3);
vector<float> masses(num_particles);
vector<char> types(num_particles);

// Копируем данные из структур
for (int i = 0; i < num_particles; i++) {
    ids[i] = particles[i].id;
    positions[i*3 + 0] = particles[i].position[0];
    positions[i*3 + 1] = particles[i].position[1];
    positions[i*3 + 2] = particles[i].position[2];
    // ... аналогично для остальных полей
}

// Отправка каждого поля отдельно
MPI_Send(ids.data(), num_particles, MPI_INT, dest, 0, comm);
MPI_Send(positions.data(), num_particles * 3, MPI_DOUBLE, dest, 1, comm);
MPI_Send(velocities.data(), num_particles * 3, MPI_DOUBLE, dest, 2, comm);
MPI_Send(masses.data(), num_particles, MPI_FLOAT, dest, 3, comm);
MPI_Send(types.data(), num_particles, MPI_CHAR, dest, 4, comm);
```

#### Преимущества

1. **Простота** - легко понять и реализовать
2. **Нет overhead создания типов** - используются только встроенные типы
3. **Гибкость** - легко отправить только нужные поля

#### Недостатки

1. **Множественные сообщения** - каждое поле = отдельное сообщение
2. **Latency** - накладные расходы на каждое сообщение
3. **Копирование данных** - нужно копировать из структур в массивы
4. **Синхронизация** - нужно следить за порядком отправки/приема

---

## Сравнение методов

### Временная сложность

| Метод | Создание | Упаковка | Передача | Распаковка | Итого |
|-------|----------|----------|----------|------------|-------|
| **Struct** | O(1) | - | O(n) | - | **O(n)** |
| **Pack** | - | O(n) | O(n) | O(n) | **O(3n)** |
| **Separate** | - | O(n) | O(k·α + n·β) | O(n) | **O(2n + k·α)** |

Где:
- n - объем данных
- k - количество полей (5 в нашем случае)
- α - latency (время инициализации сообщения)
- β - inverse bandwidth (время передачи единицы данных)

### Пространственная сложность

| Метод | Дополнительная память |
|-------|----------------------|
| **Struct** | O(1) - только метаданные типа |
| **Pack** | O(n) - буфер для упакованных данных |
| **Separate** | O(n) - временные массивы для полей |

### Когда использовать каждый метод

#### Производные типы (Struct)

**Используйте когда:**
- Структура данных фиксирована и не меняется
- Нужна максимальная производительность
- Структура передается многократно
- Важна портабельность между архитектурами

**Не используйте когда:**
- Структура часто меняется
- Нужна условная передача полей
- Структура используется редко (overhead создания типа)

#### Упаковка/распаковка (Pack)

**Используйте когда:**
- Нужна гибкость в выборе полей
- Требуется кросс-платформенный формат
- Нужно версионирование данных
- Структура динамическая

**Не используйте когда:**
- Критична производительность
- Структура простая и фиксированная
- Объем данных очень большой (overhead копирования)

#### Отдельные поля (Separate)

**Используйте когда:**
- Структура очень простая (2-3 поля)
- Нужна максимальная простота кода
- Часто передаются только некоторые поля

**Не используйте когда:**
- Много полей (большой latency overhead)
- Критична производительность
- Нужна атомарность передачи

---

## Производительность и оптимизации

### Факторы, влияющие на производительность

#### 1. Размер данных

**Малые данные (< 1KB):**
- Доминирует latency
- Separate метод страдает от множественных сообщений
- Struct и Pack примерно равны

**Средние данные (1KB - 1MB):**
- Баланс между latency и bandwidth
- Struct обычно быстрее Pack из-за отсутствия копирования
- Separate значительно медленнее

**Большие данные (> 1MB):**
- Доминирует bandwidth
- Overhead упаковки становится заметным
- Struct показывает лучшую производительность

#### 2. Количество процессов

**Малое количество (2-4):**
- Влияние latency минимально
- Все методы работают примерно одинаково

**Среднее количество (8-32):**
- Начинает проявляться разница
- Struct выигрывает за счет меньшего количества операций

**Большое количество (64+):**
- Критична эффективность коммуникаций
- Struct значительно быстрее остальных

#### 3. Сетевая архитектура

**Shared Memory (один узел):**
- Latency минимален (~0.1 μs)
- Bandwidth максимален (~10-50 GB/s)
- Разница между методами минимальна

**InfiniBand:**
- Latency низкий (~1-2 μs)
- Bandwidth высокий (~10-100 Gb/s)
- Struct выигрывает за счет RDMA оптимизаций

**Ethernet:**
- Latency высокий (~10-100 μs)
- Bandwidth средний (~1-10 Gb/s)
- Separate метод особенно медленный из-за latency

### Оптимизации

#### Для производных типов

1. **Переиспользование типов:**
```cpp
// Создаем тип один раз
static MPI_Datatype particle_type = MPI_DATATYPE_NULL;
if (particle_type == MPI_DATATYPE_NULL) {
    particle_type = create_particle_type();
}
```

2. **Использование MPI_Type_contiguous для массивов:**
```cpp
MPI_Datatype array_type;
MPI_Type_contiguous(num_particles, particle_type, &array_type);
MPI_Type_commit(&array_type);
```

#### Для упаковки/распаковки

1. **Переиспользование буфера:**
```cpp
static vector<char> buffer;
if (buffer.size() < pack_size) {
    buffer.resize(pack_size);
}
```

2. **Batch упаковка:**
```cpp
// Упаковываем несколько структур за раз
const int batch_size = 100;
for (int i = 0; i < num_particles; i += batch_size) {
    int count = min(batch_size, num_particles - i);
    // Упаковываем batch
}
```

#### Для отдельных полей

1. **Использование неблокирующих операций:**
```cpp
vector<MPI_Request> requests(5);
MPI_Isend(ids.data(), num_particles, MPI_INT, dest, 0, comm, &requests[0]);
MPI_Isend(positions.data(), num_particles*3, MPI_DOUBLE, dest, 1, comm, &requests[1]);
// ...
MPI_Waitall(5, requests.data(), MPI_STATUSES_IGNORE);
```

2. **Объединение полей одного типа:**
```cpp
// Вместо отдельных position и velocity
vector<double> coords(num_particles * 6);  // position + velocity
MPI_Send(coords.data(), num_particles * 6, MPI_DOUBLE, dest, tag, comm);
```

---

## Реализация в задаче

### Структура данных

```cpp
struct Particle {
    int id;              // Уникальный идентификатор
    double position[3];  // Координаты в 3D пространстве
    double velocity[3];  // Скорость по трем осям
    float mass;          // Масса частицы
    char type;           // Тип частицы (A-Z)
};
```

### Параметры тестирования

- **Методы:** struct, pack, separate
- **Размеры данных:** 100, 1000, 10000, 100000 структур
- **Количество процессов:** 2, 4, 8, 16, 32, 64
- **Итераций:** 100 (для усреднения)

### Измеряемые метрики

1. **Total Time** - общее время всех итераций
2. **Average Time** - среднее время одной итерации

### Формат вывода

```
<total_time> <avg_time_per_iteration>
```

Пример:
```
0.12345678901234567 0.00123456789012346
```

---

## Анализ результатов

### Ожидаемые результаты

#### Малые данные (100-1000 структур)

**Производительность:**
```
Struct ≈ Pack > Separate
```

**Причины:**
- Latency доминирует
- Separate страдает от 5 сообщений
- Overhead упаковки минимален

#### Средние данные (10000 структур)

**Производительность:**
```
Struct > Pack > Separate
```

**Причины:**
- Overhead упаковки становится заметным
- Struct избегает копирования
- Separate все еще медленный из-за latency

#### Большие данные (100000 структур)

**Производительность:**
```
Struct >> Pack > Separate
```

**Причины:**
- Копирование данных в Pack занимает значительное время
- Struct может использовать zero-copy и RDMA
- Separate ограничен bandwidth

### Speedup относительно Baseline

Ожидаемый speedup метода Struct относительно Separate:

| Размер данных | 2 процесса | 16 процессов | 64 процесса |
|---------------|------------|--------------|-------------|
| 100 структур | 1.5x | 2.0x | 2.5x |
| 1000 структур | 2.0x | 3.0x | 4.0x |
| 10000 структур | 2.5x | 4.0x | 5.0x |
| 100000 структур | 3.0x | 5.0x | 6.0x |

---

## Практические рекомендации

### Выбор метода

1. **Для production кода:**
   - Используйте производные типы (Struct)
   - Создавайте типы один раз при инициализации
   - Переиспользуйте типы для всех операций

2. **Для прототипирования:**
   - Начните с отдельных полей (Separate)
   - Переходите на Struct при оптимизации
   - Используйте Pack только если нужна гибкость

3. **Для сложных структур:**
   - Используйте Pack если структура динамическая
   - Добавьте версионирование для совместимости
   - Документируйте формат упаковки

### Отладка

1. **Проверка корректности:**
```cpp
// Сравните результаты всех трех методов
assert(result_struct == result_pack);
assert(result_pack == result_separate);
```

2. **Измерение overhead:**
```cpp
// Измерьте время создания типа
double start = MPI_Wtime();
MPI_Datatype type = create_particle_type();
double creation_time = MPI_Wtime() - start;
```

3. **Профилирование:**
```cpp
// Используйте MPI_Wtime для детального профилирования
double pack_time, send_time, unpack_time;
// Измеряйте каждый этап отдельно
```

---

## Заключение

Производные типы данных MPI - мощный инструмент для эффективной передачи структурированных данных. Правильный выбор метода зависит от:

- Размера данных
- Частоты использования
- Требований к гибкости
- Целевой архитектуры

В большинстве случаев производные типы (Struct) обеспечивают лучшую производительность и должны быть методом выбора для production кода.