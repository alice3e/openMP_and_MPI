/**
 * Task 5: Исследование баланса вычислений и коммуникаций (MPI)
 * 
 * Программа с конфигурируемым объемом вычислений и коммуникаций для
 * исследования производительности при различном балансе.
 * 
 * Параметры:
 * - compute_us: время вычислений в микросекундах на итерацию
 * - message_size: размер сообщения в байтах (double элементов)
 * - num_iterations: количество итераций обмена сообщениями
 * 
 * Использование:
 *   mpirun -np <N> ./bin/task5_compute_comm_balance <compute_us> <message_size> <num_iterations>
 * 
 * Примеры:
 *   mpirun -np 4 ./bin/task5_compute_comm_balance 1000 1024 100
 *   (1ms вычислений, 1024 doubles = 8KB, 100 итераций)
 * 
 * Выход:
 *   <checksum> <execution_time>
 */

#include <mpi.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <unistd.h>
#include <chrono>
#include <thread>

using namespace std;

/**
 * Эмуляция вычислительной нагрузки
 * Выполняет бесполезные вычисления для имитации работы
 */
void compute_workload(int microseconds) {
    auto start = chrono::high_resolution_clock::now();
    auto target = start + chrono::microseconds(microseconds);
    
    // Выполняем вычисления до достижения целевого времени
    volatile double result = 0.0;
    int iterations = 0;
    
    while (chrono::high_resolution_clock::now() < target) {
        // Простые математические операции
        for (int i = 0; i < 100; ++i) {
            result += sqrt(static_cast<double>(iterations + i)) * 
                     sin(static_cast<double>(iterations + i));
        }
        iterations++;
    }
}

/**
 * Кольцевая топология: каждый процесс отправляет данные следующему
 * и получает от предыдущего
 */
void ring_communication(int rank, int size, int message_size, int num_iterations,
                       int compute_us, double& checksum) {
    vector<double> send_buffer(message_size);
    vector<double> recv_buffer(message_size);
    
    // Инициализация буфера
    for (int i = 0; i < message_size; ++i) {
        send_buffer[i] = rank * 1000.0 + i;
    }
    
    int next = (rank + 1) % size;
    int prev = (rank - 1 + size) % size;
    
    checksum = 0.0;
    
    for (int iter = 0; iter < num_iterations; ++iter) {
        // Вычислительная фаза
        compute_workload(compute_us);
        
        // Коммуникационная фаза
        MPI_Sendrecv(
            send_buffer.data(), message_size, MPI_DOUBLE, next, 0,
            recv_buffer.data(), message_size, MPI_DOUBLE, prev, 0,
            MPI_COMM_WORLD, MPI_STATUS_IGNORE
        );
        
        // Обновляем данные для следующей итерации
        for (int i = 0; i < message_size; ++i) {
            send_buffer[i] = recv_buffer[i] + 1.0;
            checksum += recv_buffer[i];
        }
    }
}

/**
 * All-to-all коммуникация: каждый процесс обменивается данными со всеми
 */
void alltoall_communication(int rank, int size, int message_size, int num_iterations,
                           int compute_us, double& checksum) {
    int chunk_size = message_size / size;
    if (chunk_size == 0) chunk_size = 1;
    
    vector<double> send_buffer(chunk_size * size);
    vector<double> recv_buffer(chunk_size * size);
    
    // Инициализация буфера
    for (int i = 0; i < chunk_size * size; ++i) {
        send_buffer[i] = rank * 1000.0 + i;
    }
    
    checksum = 0.0;
    
    for (int iter = 0; iter < num_iterations; ++iter) {
        // Вычислительная фаза
        compute_workload(compute_us);
        
        // Коммуникационная фаза
        MPI_Alltoall(
            send_buffer.data(), chunk_size, MPI_DOUBLE,
            recv_buffer.data(), chunk_size, MPI_DOUBLE,
            MPI_COMM_WORLD
        );
        
        // Обновляем данные
        for (int i = 0; i < chunk_size * size; ++i) {
            send_buffer[i] = recv_buffer[i] + 1.0;
            checksum += recv_buffer[i];
        }
    }
}

/**
 * Broadcast коммуникация: процесс 0 рассылает данные всем
 */
void broadcast_communication(int rank, int size, int message_size, int num_iterations,
                            int compute_us, double& checksum) {
    vector<double> buffer(message_size);
    
    // Инициализация буфера на процессе 0
    if (rank == 0) {
        for (int i = 0; i < message_size; ++i) {
            buffer[i] = i * 1.0;
        }
    }
    
    checksum = 0.0;
    
    for (int iter = 0; iter < num_iterations; ++iter) {
        // Вычислительная фаза
        compute_workload(compute_us);
        
        // Коммуникационная фаза
        MPI_Bcast(buffer.data(), message_size, MPI_DOUBLE, 0, MPI_COMM_WORLD);
        
        // Обновляем данные
        for (int i = 0; i < message_size; ++i) {
            buffer[i] += rank * 0.1;
            checksum += buffer[i];
        }
    }
}

/**
 * Reduce коммуникация: все процессы отправляют данные процессу 0
 */
void reduce_communication(int rank, int size, int message_size, int num_iterations,
                         int compute_us, double& checksum) {
    vector<double> send_buffer(message_size);
    vector<double> recv_buffer(message_size);
    
    // Инициализация буфера
    for (int i = 0; i < message_size; ++i) {
        send_buffer[i] = rank * 100.0 + i;
    }
    
    checksum = 0.0;
    
    for (int iter = 0; iter < num_iterations; ++iter) {
        // Вычислительная фаза
        compute_workload(compute_us);
        
        // Коммуникационная фаза
        MPI_Reduce(
            send_buffer.data(), recv_buffer.data(), message_size,
            MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD
        );
        
        // Обновляем данные
        if (rank == 0) {
            for (int i = 0; i < message_size; ++i) {
                send_buffer[i] = recv_buffer[i] / size;
                checksum += recv_buffer[i];
            }
        } else {
            for (int i = 0; i < message_size; ++i) {
                send_buffer[i] += 1.0;
                checksum += send_buffer[i];
            }
        }
        
        // Broadcast обновленных данных от процесса 0
        MPI_Bcast(send_buffer.data(), message_size, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    }
}

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);
    
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    // Проверка аргументов
    if (argc != 5) {
        if (rank == 0) {
            cerr << "Usage: " << argv[0] << " <pattern> <compute_us> <message_size> <num_iterations>" << endl;
            cerr << "  pattern: 'ring', 'alltoall', 'broadcast', or 'reduce'" << endl;
            cerr << "  compute_us: computation time in microseconds per iteration" << endl;
            cerr << "  message_size: message size in number of doubles" << endl;
            cerr << "  num_iterations: number of communication iterations" << endl;
            cerr << "\nExamples:" << endl;
            cerr << "  mpirun -np 4 " << argv[0] << " ring 1000 1024 100" << endl;
            cerr << "  mpirun -np 4 " << argv[0] << " alltoall 5000 512 50" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    string pattern = argv[1];
    int compute_us = atoi(argv[2]);
    int message_size = atoi(argv[3]);
    int num_iterations = atoi(argv[4]);
    
    if (compute_us < 0 || message_size <= 0 || num_iterations <= 0) {
        if (rank == 0) {
            cerr << "Error: All parameters must be positive" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    double checksum = 0.0;
    
    // Синхронизация перед началом измерений
    MPI_Barrier(MPI_COMM_WORLD);
    double start_time = MPI_Wtime();
    
    // Выполнение выбранного паттерна коммуникации
    if (pattern == "ring") {
        ring_communication(rank, size, message_size, num_iterations, compute_us, checksum);
    } else if (pattern == "alltoall") {
        alltoall_communication(rank, size, message_size, num_iterations, compute_us, checksum);
    } else if (pattern == "broadcast") {
        broadcast_communication(rank, size, message_size, num_iterations, compute_us, checksum);
    } else if (pattern == "reduce") {
        reduce_communication(rank, size, message_size, num_iterations, compute_us, checksum);
    } else {
        if (rank == 0) {
            cerr << "Error: Unknown pattern '" << pattern << "'" << endl;
            cerr << "Available patterns: 'ring', 'alltoall', 'broadcast', 'reduce'" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    MPI_Barrier(MPI_COMM_WORLD);
    double end_time = MPI_Wtime();
    
    // Собираем контрольные суммы со всех процессов
    double global_checksum;
    MPI_Reduce(&checksum, &global_checksum, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
    
    // Процесс 0 выводит результат
    if (rank == 0) {
        double elapsed_time = end_time - start_time;
        cout << fixed << setprecision(17) << global_checksum << " ";
        cout << fixed << setprecision(17) << elapsed_time << endl;
    }
    
    MPI_Finalize();
    return 0;
}