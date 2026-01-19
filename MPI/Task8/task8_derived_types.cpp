/**
 * Task 8: Сравнение методов передачи производных типов данных (MPI)
 * 
 * Программа сравнивает три метода передачи структурированных данных:
 * 1. Производные типы данных (MPI_Type_create_struct)
 * 2. Упаковка/распаковка (MPI_Pack/MPI_Unpack)
 * 3. Отправка отдельных полей (baseline)
 * 
 * Алгоритм:
 * 1. Процесс 0 создает массив структур
 * 2. Данные передаются от процесса 0 к процессу 1 одним из трех методов
 * 3. Измеряется время передачи
 * 4. Процесс 0 выводит результаты
 * 
 * Использование:
 *   mpirun -np <N> ./bin/task8_derived_types <method> <num_structs> <num_iterations>
 * 
 * Параметры:
 *   method: struct | pack | separate
 *   num_structs: количество структур для передачи
 *   num_iterations: количество итераций для усреднения
 * 
 * Выход:
 *   <total_time> <avg_time_per_iteration>
 */

#include <mpi.h>
#include <iostream>
#include <vector>
#include <string>
#include <cstring>
#include <iomanip>
#include <cstdlib>

using namespace std;

// Структура данных для передачи
// Содержит разные типы данных для демонстрации производных типов
struct Particle {
    int id;              // 4 байта
    double position[3];  // 24 байта
    double velocity[3];  // 24 байта
    float mass;          // 4 байта
    char type;           // 1 байт
    // Итого: 57 байт данных (+ padding)
};

/**
 * Метод 1: Использование производных типов данных MPI
 * Создает MPI_Datatype для структуры Particle
 */
MPI_Datatype create_particle_type() {
    MPI_Datatype particle_type;
    
    // Количество блоков в структуре
    const int count = 5;
    
    // Количество элементов в каждом блоке
    int blocklengths[count] = {1, 3, 3, 1, 1};
    
    // Типы данных каждого блока
    MPI_Datatype types[count] = {
        MPI_INT,      // id
        MPI_DOUBLE,   // position[3]
        MPI_DOUBLE,   // velocity[3]
        MPI_FLOAT,    // mass
        MPI_CHAR      // type
    };
    
    // Смещения полей в структуре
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
    
    // Создаем производный тип
    MPI_Type_create_struct(count, blocklengths, displacements, types, &particle_type);
    MPI_Type_commit(&particle_type);
    
    return particle_type;
}

/**
 * Метод 1: Передача с использованием производного типа
 */
double method_struct(vector<Particle>& particles, int num_iterations, int rank) {
    MPI_Datatype particle_type = create_particle_type();
    int num_particles = particles.size();
    
    double total_time = 0.0;
    
    for (int iter = 0; iter < num_iterations; iter++) {
        MPI_Barrier(MPI_COMM_WORLD);
        double start_time = MPI_Wtime();
        
        if (rank == 0) {
            // Отправка массива структур одной операцией
            MPI_Send(particles.data(), num_particles, particle_type, 1, 0, MPI_COMM_WORLD);
        } else if (rank == 1) {
            // Прием массива структур
            MPI_Recv(particles.data(), num_particles, particle_type, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }
        
        MPI_Barrier(MPI_COMM_WORLD);
        double end_time = MPI_Wtime();
        
        total_time += (end_time - start_time);
    }
    
    MPI_Type_free(&particle_type);
    return total_time;
}

/**
 * Метод 2: Упаковка и распаковка данных
 */
double method_pack(vector<Particle>& particles, int num_iterations, int rank) {
    int num_particles = particles.size();
    
    // Вычисляем размер буфера для упаковки
    int pack_size = 0;
    int position;
    
    // Размер для одной структуры
    int single_size = 0;
    MPI_Pack_size(1, MPI_INT, MPI_COMM_WORLD, &position);
    single_size += position;
    MPI_Pack_size(3, MPI_DOUBLE, MPI_COMM_WORLD, &position);
    single_size += position;
    MPI_Pack_size(3, MPI_DOUBLE, MPI_COMM_WORLD, &position);
    single_size += position;
    MPI_Pack_size(1, MPI_FLOAT, MPI_COMM_WORLD, &position);
    single_size += position;
    MPI_Pack_size(1, MPI_CHAR, MPI_COMM_WORLD, &position);
    single_size += position;
    
    pack_size = single_size * num_particles;
    
    vector<char> buffer(pack_size);
    double total_time = 0.0;
    
    for (int iter = 0; iter < num_iterations; iter++) {
        MPI_Barrier(MPI_COMM_WORLD);
        double start_time = MPI_Wtime();
        
        if (rank == 0) {
            // Упаковка данных
            position = 0;
            for (int i = 0; i < num_particles; i++) {
                MPI_Pack(&particles[i].id, 1, MPI_INT, buffer.data(), pack_size, &position, MPI_COMM_WORLD);
                MPI_Pack(particles[i].position, 3, MPI_DOUBLE, buffer.data(), pack_size, &position, MPI_COMM_WORLD);
                MPI_Pack(particles[i].velocity, 3, MPI_DOUBLE, buffer.data(), pack_size, &position, MPI_COMM_WORLD);
                MPI_Pack(&particles[i].mass, 1, MPI_FLOAT, buffer.data(), pack_size, &position, MPI_COMM_WORLD);
                MPI_Pack(&particles[i].type, 1, MPI_CHAR, buffer.data(), pack_size, &position, MPI_COMM_WORLD);
            }
            
            // Отправка упакованных данных
            MPI_Send(buffer.data(), position, MPI_PACKED, 1, 0, MPI_COMM_WORLD);
        } else if (rank == 1) {
            // Прием упакованных данных
            MPI_Recv(buffer.data(), pack_size, MPI_PACKED, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            
            // Распаковка данных
            position = 0;
            for (int i = 0; i < num_particles; i++) {
                MPI_Unpack(buffer.data(), pack_size, &position, &particles[i].id, 1, MPI_INT, MPI_COMM_WORLD);
                MPI_Unpack(buffer.data(), pack_size, &position, particles[i].position, 3, MPI_DOUBLE, MPI_COMM_WORLD);
                MPI_Unpack(buffer.data(), pack_size, &position, particles[i].velocity, 3, MPI_DOUBLE, MPI_COMM_WORLD);
                MPI_Unpack(buffer.data(), pack_size, &position, &particles[i].mass, 1, MPI_FLOAT, MPI_COMM_WORLD);
                MPI_Unpack(buffer.data(), pack_size, &position, &particles[i].type, 1, MPI_CHAR, MPI_COMM_WORLD);
            }
        }
        
        MPI_Barrier(MPI_COMM_WORLD);
        double end_time = MPI_Wtime();
        
        total_time += (end_time - start_time);
    }
    
    return total_time;
}

/**
 * Метод 3: Отправка отдельных полей (baseline)
 */
double method_separate(vector<Particle>& particles, int num_iterations, int rank) {
    int num_particles = particles.size();
    
    // Создаем отдельные массивы для каждого поля
    vector<int> ids(num_particles);
    vector<double> positions(num_particles * 3);
    vector<double> velocities(num_particles * 3);
    vector<float> masses(num_particles);
    vector<char> types(num_particles);
    
    double total_time = 0.0;
    
    for (int iter = 0; iter < num_iterations; iter++) {
        MPI_Barrier(MPI_COMM_WORLD);
        double start_time = MPI_Wtime();
        
        if (rank == 0) {
            // Копируем данные из структур в отдельные массивы
            for (int i = 0; i < num_particles; i++) {
                ids[i] = particles[i].id;
                positions[i*3 + 0] = particles[i].position[0];
                positions[i*3 + 1] = particles[i].position[1];
                positions[i*3 + 2] = particles[i].position[2];
                velocities[i*3 + 0] = particles[i].velocity[0];
                velocities[i*3 + 1] = particles[i].velocity[1];
                velocities[i*3 + 2] = particles[i].velocity[2];
                masses[i] = particles[i].mass;
                types[i] = particles[i].type;
            }
            
            // Отправка каждого поля отдельно
            MPI_Send(ids.data(), num_particles, MPI_INT, 1, 0, MPI_COMM_WORLD);
            MPI_Send(positions.data(), num_particles * 3, MPI_DOUBLE, 1, 1, MPI_COMM_WORLD);
            MPI_Send(velocities.data(), num_particles * 3, MPI_DOUBLE, 1, 2, MPI_COMM_WORLD);
            MPI_Send(masses.data(), num_particles, MPI_FLOAT, 1, 3, MPI_COMM_WORLD);
            MPI_Send(types.data(), num_particles, MPI_CHAR, 1, 4, MPI_COMM_WORLD);
        } else if (rank == 1) {
            // Прием каждого поля отдельно
            MPI_Recv(ids.data(), num_particles, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            MPI_Recv(positions.data(), num_particles * 3, MPI_DOUBLE, 0, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            MPI_Recv(velocities.data(), num_particles * 3, MPI_DOUBLE, 0, 2, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            MPI_Recv(masses.data(), num_particles, MPI_FLOAT, 0, 3, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            MPI_Recv(types.data(), num_particles, MPI_CHAR, 0, 4, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            
            // Копируем данные обратно в структуры
            for (int i = 0; i < num_particles; i++) {
                particles[i].id = ids[i];
                particles[i].position[0] = positions[i*3 + 0];
                particles[i].position[1] = positions[i*3 + 1];
                particles[i].position[2] = positions[i*3 + 2];
                particles[i].velocity[0] = velocities[i*3 + 0];
                particles[i].velocity[1] = velocities[i*3 + 1];
                particles[i].velocity[2] = velocities[i*3 + 2];
                particles[i].mass = masses[i];
                particles[i].type = types[i];
            }
        }
        
        MPI_Barrier(MPI_COMM_WORLD);
        double end_time = MPI_Wtime();
        
        total_time += (end_time - start_time);
    }
    
    return total_time;
}

int main(int argc, char* argv[]) {
    // Инициализация MPI
    MPI_Init(&argc, &argv);
    
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    // Проверка количества процессов
    if (size < 2) {
        if (rank == 0) {
            cerr << "Error: This program requires at least 2 processes" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    // Проверка аргументов командной строки
    if (argc != 4) {
        if (rank == 0) {
            cerr << "Usage: " << argv[0] << " <method> <num_structs> <num_iterations>" << endl;
            cerr << "  method: struct | pack | separate" << endl;
            cerr << "  num_structs: number of structures to transfer" << endl;
            cerr << "  num_iterations: number of iterations for averaging" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    string method = argv[1];
    int num_structs = atoi(argv[2]);
    int num_iterations = atoi(argv[3]);
    
    // Валидация параметров
    if (num_structs <= 0 || num_iterations <= 0) {
        if (rank == 0) {
            cerr << "Error: num_structs and num_iterations must be positive" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    if (method != "struct" && method != "pack" && method != "separate") {
        if (rank == 0) {
            cerr << "Error: method must be 'struct', 'pack', or 'separate'" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    // Создаем массив структур
    vector<Particle> particles(num_structs);
    
    // Инициализация данных (только на процессе 0)
    if (rank == 0) {
        for (int i = 0; i < num_structs; i++) {
            particles[i].id = i;
            particles[i].position[0] = i * 1.0;
            particles[i].position[1] = i * 2.0;
            particles[i].position[2] = i * 3.0;
            particles[i].velocity[0] = i * 0.1;
            particles[i].velocity[1] = i * 0.2;
            particles[i].velocity[2] = i * 0.3;
            particles[i].mass = i * 1.5f;
            particles[i].type = 'A' + (i % 26);
        }
    }
    
    // Выполняем выбранный метод
    double total_time = 0.0;
    
    if (method == "struct") {
        total_time = method_struct(particles, num_iterations, rank);
    } else if (method == "pack") {
        total_time = method_pack(particles, num_iterations, rank);
    } else if (method == "separate") {
        total_time = method_separate(particles, num_iterations, rank);
    }
    
    // Процесс 0 выводит результаты
    if (rank == 0) {
        double avg_time = total_time / num_iterations;
        
        // Формат вывода: <total_time> <avg_time_per_iteration>
        cout << fixed << setprecision(17) << total_time << " ";
        cout << fixed << setprecision(17) << avg_time << endl;
    }
    
    // Завершение MPI
    MPI_Finalize();
    return 0;
}