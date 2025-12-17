/**
 * Task 7: Неблокирующие операции передачи данных
 * 
 * Программа на основе Task 5 с использованием неблокирующих операций (MPI_Isend/MPI_Irecv).
 * Цель: оценить необходимое количество вычислительных операций для полного совмещения
 * передачи данных и вычислений.
 * 
 * Реализованы два варианта:
 * 1. Блокирующий (blocking) - для сравнения
 * 2. Неблокирующий (nonblocking) - с совмещением вычислений и коммуникаций
 * 
 * Использование:
 *   mpirun -np <N> ./bin/task7_nonblocking <mode> <pattern> <compute_us> <message_size> <num_iterations>
 * 
 * Параметры:
 *   mode            - "blocking" или "nonblocking"
 *   pattern         - "ring", "alltoall", "broadcast", "reduce"
 *   compute_us      - время вычислений в микросекундах (0-10000)
 *   message_size    - размер сообщения в doubles (128, 1024, 8192)
 *   num_iterations  - количество итераций (10-1000)
 * 
 * Выход:
 *   <total_time> <comm_time> <comp_time> <overlap_efficiency>
 */

#include <mpi.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <string>
#include <algorithm>

using namespace std;

/**
 * Выполняет вычислительную нагрузку заданной длительности
 */
void compute_workload(double target_us) {
    if (target_us <= 0) return;
    
    double start = MPI_Wtime();
    double target_sec = target_us / 1e6;
    
    // Выполняем вычисления до достижения целевого времени
    volatile double result = 0.0;
    while ((MPI_Wtime() - start) < target_sec) {
        for (int i = 0; i < 100; ++i) {
            result += sin(i) * cos(i) + sqrt(i + 1.0);
        }
    }
}

/**
 * Блокирующая кольцевая коммуникация
 */
void blocking_ring_communication(int rank, int size, vector<double>& send_buf, 
                                 vector<double>& recv_buf, int iterations) {
    int next = (rank + 1) % size;
    int prev = (rank - 1 + size) % size;
    
    for (int iter = 0; iter < iterations; ++iter) {
        MPI_Sendrecv(
            send_buf.data(), send_buf.size(), MPI_DOUBLE, next, 0,
            recv_buf.data(), recv_buf.size(), MPI_DOUBLE, prev, 0,
            MPI_COMM_WORLD, MPI_STATUS_IGNORE
        );
    }
}

/**
 * Неблокирующая кольцевая коммуникация с совмещением вычислений
 */
void nonblocking_ring_communication(int rank, int size, vector<double>& send_buf, 
                                    vector<double>& recv_buf, int iterations, double compute_us) {
    int next = (rank + 1) % size;
    int prev = (rank - 1 + size) % size;
    
    for (int iter = 0; iter < iterations; ++iter) {
        MPI_Request requests[2];
        
        // Инициируем неблокирующие операции
        MPI_Isend(send_buf.data(), send_buf.size(), MPI_DOUBLE, next, 0, MPI_COMM_WORLD, &requests[0]);
        MPI_Irecv(recv_buf.data(), recv_buf.size(), MPI_DOUBLE, prev, 0, MPI_COMM_WORLD, &requests[1]);
        
        // Выполняем вычисления во время передачи данных
        compute_workload(compute_us);
        
        // Ждем завершения коммуникаций
        MPI_Waitall(2, requests, MPI_STATUSES_IGNORE);
    }
}

/**
 * Блокирующая коммуникация all-to-all
 */
void blocking_alltoall_communication(int rank, int size, vector<double>& send_buf, 
                                     vector<double>& recv_buf, int iterations) {
    int msg_size = send_buf.size();
    
    for (int iter = 0; iter < iterations; ++iter) {
        for (int i = 0; i < size; ++i) {
            if (i != rank) {
                MPI_Sendrecv(
                    send_buf.data(), msg_size, MPI_DOUBLE, i, 0,
                    recv_buf.data(), msg_size, MPI_DOUBLE, i, 0,
                    MPI_COMM_WORLD, MPI_STATUS_IGNORE
                );
            }
        }
    }
}

/**
 * Неблокирующая коммуникация all-to-all с совмещением вычислений
 */
void nonblocking_alltoall_communication(int rank, int size, vector<double>& send_buf, 
                                        vector<double>& recv_buf, int iterations, double compute_us) {
    int msg_size = send_buf.size();
    
    for (int iter = 0; iter < iterations; ++iter) {
        vector<MPI_Request> requests;
        
        // Инициируем все неблокирующие операции
        for (int i = 0; i < size; ++i) {
            if (i != rank) {
                MPI_Request req_send, req_recv;
                MPI_Isend(send_buf.data(), msg_size, MPI_DOUBLE, i, 0, MPI_COMM_WORLD, &req_send);
                MPI_Irecv(recv_buf.data(), msg_size, MPI_DOUBLE, i, 0, MPI_COMM_WORLD, &req_recv);
                requests.push_back(req_send);
                requests.push_back(req_recv);
            }
        }
        
        // Выполняем вычисления во время передачи данных
        compute_workload(compute_us);
        
        // Ждем завершения всех коммуникаций
        MPI_Waitall(requests.size(), requests.data(), MPI_STATUSES_IGNORE);
    }
}

/**
 * Блокирующий broadcast
 */
void blocking_broadcast_communication(int rank, vector<double>& buffer, int iterations) {
    for (int iter = 0; iter < iterations; ++iter) {
        MPI_Bcast(buffer.data(), buffer.size(), MPI_DOUBLE, 0, MPI_COMM_WORLD);
    }
}

/**
 * Неблокирующий broadcast с совмещением вычислений
 */
void nonblocking_broadcast_communication(int rank, vector<double>& buffer, int iterations, double compute_us) {
    for (int iter = 0; iter < iterations; ++iter) {
        MPI_Request request;
        
        // Инициируем неблокирующий broadcast
        MPI_Ibcast(buffer.data(), buffer.size(), MPI_DOUBLE, 0, MPI_COMM_WORLD, &request);
        
        // Выполняем вычисления во время передачи данных
        compute_workload(compute_us);
        
        // Ждем завершения broadcast
        MPI_Wait(&request, MPI_STATUS_IGNORE);
    }
}

/**
 * Блокирующий reduce
 */
void blocking_reduce_communication(int rank, vector<double>& send_buf, vector<double>& recv_buf, int iterations) {
    for (int iter = 0; iter < iterations; ++iter) {
        MPI_Reduce(send_buf.data(), recv_buf.data(), send_buf.size(), 
                   MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
    }
}

/**
 * Неблокирующий reduce с совмещением вычислений
 */
void nonblocking_reduce_communication(int rank, vector<double>& send_buf, vector<double>& recv_buf, 
                                      int iterations, double compute_us) {
    for (int iter = 0; iter < iterations; ++iter) {
        MPI_Request request;
        
        // Инициируем неблокирующий reduce
        MPI_Ireduce(send_buf.data(), recv_buf.data(), send_buf.size(), 
                    MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD, &request);
        
        // Выполняем вычисления во время передачи данных
        compute_workload(compute_us);
        
        // Ждем завершения reduce
        MPI_Wait(&request, MPI_STATUS_IGNORE);
    }
}

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);
    
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    // Проверка аргументов
    if (argc != 6) {
        if (rank == 0) {
            cerr << "Usage: " << argv[0] << " <mode> <pattern> <compute_us> <message_size> <num_iterations>" << endl;
            cerr << "  mode: 'blocking' or 'nonblocking'" << endl;
            cerr << "  pattern: 'ring', 'alltoall', 'broadcast', 'reduce'" << endl;
            cerr << "  compute_us: computation time in microseconds (0-10000)" << endl;
            cerr << "  message_size: message size in doubles (e.g., 128, 1024, 8192)" << endl;
            cerr << "  num_iterations: number of iterations (10-1000)" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    string mode = argv[1];
    string pattern = argv[2];
    double compute_us = atof(argv[3]);
    int message_size = atoi(argv[4]);
    int num_iterations = atoi(argv[5]);
    
    // Валидация параметров
    if (mode != "blocking" && mode != "nonblocking") {
        if (rank == 0) {
            cerr << "Error: mode must be 'blocking' or 'nonblocking'" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    if (pattern != "ring" && pattern != "alltoall" && pattern != "broadcast" && pattern != "reduce") {
        if (rank == 0) {
            cerr << "Error: pattern must be 'ring', 'alltoall', 'broadcast', or 'reduce'" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    // Подготовка буферов
    vector<double> send_buf(message_size, rank * 1.0);
    vector<double> recv_buf(message_size, 0.0);
    
    // Прогрев
    MPI_Barrier(MPI_COMM_WORLD);
    if (mode == "blocking") {
        if (pattern == "ring") {
            blocking_ring_communication(rank, size, send_buf, recv_buf, 5);
        }
    }
    MPI_Barrier(MPI_COMM_WORLD);
    
    // Измерение времени
    double start_time = MPI_Wtime();
    double comm_start, comm_end, comp_start, comp_end;
    double total_comm_time = 0.0;
    double total_comp_time = 0.0;
    
    if (mode == "blocking") {
        // Блокирующий режим: коммуникация и вычисления последовательно
        comm_start = MPI_Wtime();
        if (pattern == "ring") {
            blocking_ring_communication(rank, size, send_buf, recv_buf, num_iterations);
        } else if (pattern == "alltoall") {
            blocking_alltoall_communication(rank, size, send_buf, recv_buf, num_iterations);
        } else if (pattern == "broadcast") {
            blocking_broadcast_communication(rank, send_buf, num_iterations);
        } else if (pattern == "reduce") {
            blocking_reduce_communication(rank, send_buf, recv_buf, num_iterations);
        }
        comm_end = MPI_Wtime();
        total_comm_time = comm_end - comm_start;
        
        // Вычисления после коммуникации
        comp_start = MPI_Wtime();
        for (int i = 0; i < num_iterations; ++i) {
            compute_workload(compute_us);
        }
        comp_end = MPI_Wtime();
        total_comp_time = comp_end - comp_start;
        
    } else {
        // Неблокирующий режим: коммуникация и вычисления совмещены
        if (pattern == "ring") {
            nonblocking_ring_communication(rank, size, send_buf, recv_buf, num_iterations, compute_us);
        } else if (pattern == "alltoall") {
            nonblocking_alltoall_communication(rank, size, send_buf, recv_buf, num_iterations, compute_us);
        } else if (pattern == "broadcast") {
            nonblocking_broadcast_communication(rank, send_buf, num_iterations, compute_us);
        } else if (pattern == "reduce") {
            nonblocking_reduce_communication(rank, send_buf, recv_buf, num_iterations, compute_us);
        }
        
        // В неблокирующем режиме время коммуникации и вычислений совмещено
        // Оцениваем их отдельно для анализа
        comm_start = MPI_Wtime();
        if (pattern == "ring") {
            blocking_ring_communication(rank, size, send_buf, recv_buf, num_iterations);
        } else if (pattern == "alltoall") {
            blocking_alltoall_communication(rank, size, send_buf, recv_buf, num_iterations);
        } else if (pattern == "broadcast") {
            blocking_broadcast_communication(rank, send_buf, num_iterations);
        } else if (pattern == "reduce") {
            blocking_reduce_communication(rank, send_buf, recv_buf, num_iterations);
        }
        comm_end = MPI_Wtime();
        total_comm_time = comm_end - comm_start;
        
        comp_start = MPI_Wtime();
        for (int i = 0; i < num_iterations; ++i) {
            compute_workload(compute_us);
        }
        comp_end = MPI_Wtime();
        total_comp_time = comp_end - comp_start;
    }
    
    double end_time = MPI_Wtime();
    double total_time = end_time - start_time;
    
    // Вычисляем эффективность совмещения
    // overlap_efficiency = (comm_time + comp_time - total_time) / min(comm_time, comp_time)
    double theoretical_time = total_comm_time + total_comp_time;
    double overlap_efficiency = 0.0;
    if (mode == "nonblocking" && theoretical_time > 0) {
        overlap_efficiency = (theoretical_time - total_time) / theoretical_time * 100.0;
    }
    
    // Процесс 0 выводит результат
    if (rank == 0) {
        // Формат вывода: <total_time> <comm_time> <comp_time> <overlap_efficiency>
        cout << fixed << setprecision(17) << total_time << " ";
        cout << fixed << setprecision(17) << total_comm_time << " ";
        cout << fixed << setprecision(17) << total_comp_time << " ";
        cout << fixed << setprecision(17) << overlap_efficiency << endl;
    }
    
    MPI_Finalize();
    return 0;
}