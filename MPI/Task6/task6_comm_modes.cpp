/**
 * Task 6: Сравнение режимов передачи данных MPI
 * 
 * Реализация умножения матриц с тремя режимами передачи данных:
 * 1. Синхронный (MPI_Ssend) - блокирующая отправка, завершается после начала приема
 * 2. По готовности (MPI_Rsend) - требует предварительного MPI_Recv на приемнике
 * 3. Буферизованный (MPI_Bsend) - использует пользовательский буфер
 * 
 * Программа генерирует данные в памяти на основе параметров командной строки.
 * 
 * Использование:
 *   mpirun -np <N> ./bin/task6_comm_modes <mode> <matrix_size> [seed]
 * 
 * Параметры:
 *   mode         - "standard", "synchronous", "ready", "buffered"
 *   matrix_size  - размер квадратных матриц (N x N)
 *   seed         - (опционально) seed для генератора случайных чисел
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
#include <string>
#include <cstring>

using namespace std;

/**
 * Генерирует случайную матрицу
 */
void generate_matrix(vector<double>& matrix, int size, unsigned int seed) {
    srand(seed);
    for (int i = 0; i < size * size; ++i) {
        matrix[i] = (rand() % 2000 - 1000) / 100.0; // [-10.0, 10.0]
    }
}

/**
 * Вычисляет контрольную сумму матрицы (сумма всех элементов)
 */
double compute_checksum(const vector<double>& matrix, int size) {
    double sum = 0.0;
    for (int i = 0; i < size * size; ++i) {
        sum += matrix[i];
    }
    return sum;
}

/**
 * Ленточный алгоритм умножения матриц со стандартной передачей (MPI_Send)
 */
void standard_mode_multiply(int rank, int size, int N, unsigned int seed) {
    vector<double> A, B, C;
    int rows_per_process = N / size;
    int remainder = N % size;
    
    int local_rows = rows_per_process + (rank < remainder ? 1 : 0);
    
    if (rank == 0) {
        A.resize(N * N);
        B.resize(N * N);
        generate_matrix(A, N, seed);
        generate_matrix(B, N, seed + 1);
    } else {
        B.resize(N * N);
    }
    
    vector<double> local_A(local_rows * N);
    vector<double> local_C(local_rows * N, 0.0);
    
    vector<int> sendcounts(size);
    vector<int> displs(size);
    
    if (rank == 0) {
        int offset = 0;
        for (int i = 0; i < size; ++i) {
            int rows = rows_per_process + (i < remainder ? 1 : 0);
            sendcounts[i] = rows * N;
            displs[i] = offset;
            offset += sendcounts[i];
        }
    }
    
    double start_time = MPI_Wtime();
    
    // Используем стандартный Scatterv и Bcast
    MPI_Scatterv(
        A.data(), sendcounts.data(), displs.data(), MPI_DOUBLE,
        local_A.data(), local_rows * N, MPI_DOUBLE,
        0, MPI_COMM_WORLD
    );
    
    MPI_Bcast(B.data(), N * N, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    
    // Локальное умножение
    for (int i = 0; i < local_rows; ++i) {
        for (int j = 0; j < N; ++j) {
            double sum = 0.0;
            for (int k = 0; k < N; ++k) {
                sum += local_A[i * N + k] * B[k * N + j];
            }
            local_C[i * N + j] = sum;
        }
    }
    
    if (rank == 0) {
        C.resize(N * N);
    }
    
    MPI_Gatherv(
        local_C.data(), local_rows * N, MPI_DOUBLE,
        C.data(), sendcounts.data(), displs.data(), MPI_DOUBLE,
        0, MPI_COMM_WORLD
    );
    
    double end_time = MPI_Wtime();
    
    if (rank == 0) {
        double checksum = compute_checksum(C, N);
        cout << fixed << setprecision(17) << checksum << " ";
        cout << fixed << setprecision(17) << (end_time - start_time) << endl;
    }
}

/**
 * Ленточный алгоритм с синхронной передачей (MPI_Ssend)
 */
void synchronous_mode_multiply(int rank, int size, int N, unsigned int seed) {
    vector<double> A, B, C;
    int rows_per_process = N / size;
    int remainder = N % size;
    
    int local_rows = rows_per_process + (rank < remainder ? 1 : 0);
    
    if (rank == 0) {
        A.resize(N * N);
        B.resize(N * N);
        generate_matrix(A, N, seed);
        generate_matrix(B, N, seed + 1);
    } else {
        B.resize(N * N);
    }
    
    vector<double> local_A(local_rows * N);
    vector<double> local_C(local_rows * N, 0.0);
    
    double start_time = MPI_Wtime();
    
    // Распределение строк матрицы A с использованием MPI_Ssend
    if (rank == 0) {
        int offset = 0;
        for (int i = 0; i < size; ++i) {
            int rows = rows_per_process + (i < remainder ? 1 : 0);
            int count = rows * N;
            
            if (i == 0) {
                // Процесс 0 копирует свои данные напрямую
                memcpy(local_A.data(), A.data(), count * sizeof(double));
            } else {
                // Синхронная отправка другим процессам
                MPI_Ssend(A.data() + offset, count, MPI_DOUBLE, i, 0, MPI_COMM_WORLD);
            }
            offset += count;
        }
    } else {
        MPI_Recv(local_A.data(), local_rows * N, MPI_DOUBLE, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
    
    // Broadcast матрицы B (используем стандартный Bcast для справедливого сравнения)
    MPI_Bcast(B.data(), N * N, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    
    // Локальное умножение
    for (int i = 0; i < local_rows; ++i) {
        for (int j = 0; j < N; ++j) {
            double sum = 0.0;
            for (int k = 0; k < N; ++k) {
                sum += local_A[i * N + k] * B[k * N + j];
            }
            local_C[i * N + j] = sum;
        }
    }
    
    // Сбор результатов с использованием MPI_Ssend
    if (rank == 0) {
        C.resize(N * N);
        memcpy(C.data(), local_C.data(), local_rows * N * sizeof(double));
        
        int offset = local_rows * N;
        for (int i = 1; i < size; ++i) {
            int rows = rows_per_process + (i < remainder ? 1 : 0);
            int count = rows * N;
            MPI_Recv(C.data() + offset, count, MPI_DOUBLE, i, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            offset += count;
        }
    } else {
        MPI_Ssend(local_C.data(), local_rows * N, MPI_DOUBLE, 0, 1, MPI_COMM_WORLD);
    }
    
    double end_time = MPI_Wtime();
    
    if (rank == 0) {
        double checksum = compute_checksum(C, N);
        cout << fixed << setprecision(17) << checksum << " ";
        cout << fixed << setprecision(17) << (end_time - start_time) << endl;
    }
}

/**
 * Ленточный алгоритм с передачей по готовности (MPI_Rsend)
 */
void ready_mode_multiply(int rank, int size, int N, unsigned int seed) {
    vector<double> A, B, C;
    int rows_per_process = N / size;
    int remainder = N % size;
    
    int local_rows = rows_per_process + (rank < remainder ? 1 : 0);
    
    if (rank == 0) {
        A.resize(N * N);
        B.resize(N * N);
        generate_matrix(A, N, seed);
        generate_matrix(B, N, seed + 1);
    } else {
        B.resize(N * N);
    }
    
    vector<double> local_A(local_rows * N);
    vector<double> local_C(local_rows * N, 0.0);
    
    double start_time = MPI_Wtime();
    
    // Распределение строк матрицы A с использованием MPI_Rsend
    if (rank == 0) {
        int offset = 0;
        for (int i = 0; i < size; ++i) {
            int rows = rows_per_process + (i < remainder ? 1 : 0);
            int count = rows * N;
            
            if (i == 0) {
                memcpy(local_A.data(), A.data(), count * sizeof(double));
            } else {
                // Небольшая задержка для гарантии готовности приемника
                MPI_Barrier(MPI_COMM_WORLD);
                MPI_Rsend(A.data() + offset, count, MPI_DOUBLE, i, 0, MPI_COMM_WORLD);
            }
            offset += count;
        }
    } else {
        // Сначала объявляем готовность через Irecv
        MPI_Request req;
        MPI_Irecv(local_A.data(), local_rows * N, MPI_DOUBLE, 0, 0, MPI_COMM_WORLD, &req);
        MPI_Barrier(MPI_COMM_WORLD);
        MPI_Wait(&req, MPI_STATUS_IGNORE);
    }
    
    MPI_Bcast(B.data(), N * N, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    
    // Локальное умножение
    for (int i = 0; i < local_rows; ++i) {
        for (int j = 0; j < N; ++j) {
            double sum = 0.0;
            for (int k = 0; k < N; ++k) {
                sum += local_A[i * N + k] * B[k * N + j];
            }
            local_C[i * N + j] = sum;
        }
    }
    
    // Сбор результатов с использованием MPI_Rsend
    if (rank == 0) {
        C.resize(N * N);
        memcpy(C.data(), local_C.data(), local_rows * N * sizeof(double));
        
        int offset = local_rows * N;
        for (int i = 1; i < size; ++i) {
            int rows = rows_per_process + (i < remainder ? 1 : 0);
            int count = rows * N;
            MPI_Request req;
            MPI_Irecv(C.data() + offset, count, MPI_DOUBLE, i, 1, MPI_COMM_WORLD, &req);
            MPI_Barrier(MPI_COMM_WORLD);
            MPI_Wait(&req, MPI_STATUS_IGNORE);
            offset += count;
        }
    } else {
        MPI_Barrier(MPI_COMM_WORLD);
        MPI_Rsend(local_C.data(), local_rows * N, MPI_DOUBLE, 0, 1, MPI_COMM_WORLD);
    }
    
    double end_time = MPI_Wtime();
    
    if (rank == 0) {
        double checksum = compute_checksum(C, N);
        cout << fixed << setprecision(17) << checksum << " ";
        cout << fixed << setprecision(17) << (end_time - start_time) << endl;
    }
}

/**
 * Ленточный алгоритм с буферизованной передачей (MPI_Bsend)
 */
void buffered_mode_multiply(int rank, int size, int N, unsigned int seed) {
    vector<double> A, B, C;
    int rows_per_process = N / size;
    int remainder = N % size;
    
    int local_rows = rows_per_process + (rank < remainder ? 1 : 0);
    
    // Выделяем буфер для MPI_Bsend
    int max_rows = rows_per_process + 1;
    int buffer_size = (max_rows * N * sizeof(double) + MPI_BSEND_OVERHEAD) * size;
    vector<char> buffer(buffer_size);
    MPI_Buffer_attach(buffer.data(), buffer_size);
    
    if (rank == 0) {
        A.resize(N * N);
        B.resize(N * N);
        generate_matrix(A, N, seed);
        generate_matrix(B, N, seed + 1);
    } else {
        B.resize(N * N);
    }
    
    vector<double> local_A(local_rows * N);
    vector<double> local_C(local_rows * N, 0.0);
    
    double start_time = MPI_Wtime();
    
    // Распределение строк матрицы A с использованием MPI_Bsend
    if (rank == 0) {
        int offset = 0;
        for (int i = 0; i < size; ++i) {
            int rows = rows_per_process + (i < remainder ? 1 : 0);
            int count = rows * N;
            
            if (i == 0) {
                memcpy(local_A.data(), A.data(), count * sizeof(double));
            } else {
                MPI_Bsend(A.data() + offset, count, MPI_DOUBLE, i, 0, MPI_COMM_WORLD);
            }
            offset += count;
        }
    } else {
        MPI_Recv(local_A.data(), local_rows * N, MPI_DOUBLE, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
    
    MPI_Bcast(B.data(), N * N, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    
    // Локальное умножение
    for (int i = 0; i < local_rows; ++i) {
        for (int j = 0; j < N; ++j) {
            double sum = 0.0;
            for (int k = 0; k < N; ++k) {
                sum += local_A[i * N + k] * B[k * N + j];
            }
            local_C[i * N + j] = sum;
        }
    }
    
    // Сбор результатов с использованием MPI_Bsend
    if (rank == 0) {
        C.resize(N * N);
        memcpy(C.data(), local_C.data(), local_rows * N * sizeof(double));
        
        int offset = local_rows * N;
        for (int i = 1; i < size; ++i) {
            int rows = rows_per_process + (i < remainder ? 1 : 0);
            int count = rows * N;
            MPI_Recv(C.data() + offset, count, MPI_DOUBLE, i, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            offset += count;
        }
    } else {
        MPI_Bsend(local_C.data(), local_rows * N, MPI_DOUBLE, 0, 1, MPI_COMM_WORLD);
    }
    
    double end_time = MPI_Wtime();
    
    // Отсоединяем буфер
    int detached_size;
    void* detached_buffer;
    MPI_Buffer_detach(&detached_buffer, &detached_size);
    
    if (rank == 0) {
        double checksum = compute_checksum(C, N);
        cout << fixed << setprecision(17) << checksum << " ";
        cout << fixed << setprecision(17) << (end_time - start_time) << endl;
    }
}

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);
    
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    // Проверка аргументов
    if (argc < 3 || argc > 4) {
        if (rank == 0) {
            cerr << "Usage: " << argv[0] << " <mode> <matrix_size> [seed]" << endl;
            cerr << "  mode: 'standard', 'synchronous', 'ready', or 'buffered'" << endl;
            cerr << "  matrix_size: size of square matrices (N x N)" << endl;
            cerr << "  seed: (optional) random seed (default: 42)" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    string mode = argv[1];
    int N = atoi(argv[2]);
    unsigned int seed = (argc == 4) ? atoi(argv[3]) : 42;
    
    if (N <= 0) {
        if (rank == 0) {
            cerr << "Error: matrix_size must be positive" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    if (mode == "standard") {
        standard_mode_multiply(rank, size, N, seed);
    } else if (mode == "synchronous") {
        synchronous_mode_multiply(rank, size, N, seed);
    } else if (mode == "ready") {
        ready_mode_multiply(rank, size, N, seed);
    } else if (mode == "buffered") {
        buffered_mode_multiply(rank, size, N, seed);
    } else {
        if (rank == 0) {
            cerr << "Error: Unknown mode '" << mode << "'" << endl;
            cerr << "Available modes: 'standard', 'synchronous', 'ready', 'buffered'" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    MPI_Finalize();
    return 0;
}