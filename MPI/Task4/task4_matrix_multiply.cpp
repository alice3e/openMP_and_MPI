/**
 * Task 4: Умножение матриц (MPI)
 * 
 * Реализованы два алгоритма:
 * 1. Простейший (ленточный) - каждый процесс получает строки матрицы A
 * 2. Алгоритм Фокса - блочное умножение для квадратной сетки процессов
 * 
 * Программа генерирует данные в памяти на основе параметров командной строки.
 * 
 * Использование:
 *   mpirun -np <N> ./bin/task4_matrix_multiply <algorithm> <matrix_size> [seed]
 * 
 * Параметры:
 *   algorithm    - "stripe" или "fox"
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
 * Ленточный алгоритм умножения матриц
 * Каждый процесс получает несколько строк матрицы A и всю матрицу B
 */
void stripe_matrix_multiply(int rank, int size, int N, unsigned int seed) {
    vector<double> A, B, C;
    int rows_per_process = N / size;
    int remainder = N % size;
    
    // Вычисляем количество строк для каждого процесса
    int local_rows = rows_per_process + (rank < remainder ? 1 : 0);
    int start_row = rank * rows_per_process + min(rank, remainder);
    
    // Процесс 0 генерирует матрицы
    if (rank == 0) {
        A.resize(N * N);
        B.resize(N * N);
        generate_matrix(A, N, seed);
        generate_matrix(B, N, seed + 1);
    } else {
        B.resize(N * N);
    }
    
    // Локальные данные
    vector<double> local_A(local_rows * N);
    vector<double> local_C(local_rows * N, 0.0);
    
    // Подготовка для Scatterv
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
    
    // Распределяем строки матрицы A
    MPI_Scatterv(
        A.data(), sendcounts.data(), displs.data(), MPI_DOUBLE,
        local_A.data(), local_rows * N, MPI_DOUBLE,
        0, MPI_COMM_WORLD
    );
    
    // Рассылаем всю матрицу B всем процессам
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
    
    // Собираем результат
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
 * Алгоритм Фокса для умножения матриц
 * Требует квадратное число процессов (p = q^2)
 */
void fox_matrix_multiply(int rank, int size, int N, unsigned int seed) {
    // Проверяем, что число процессов - полный квадрат
    int q = (int)sqrt(size);
    if (q * q != size) {
        if (rank == 0) {
            cerr << "Error: Fox algorithm requires square number of processes (1, 4, 9, 16, ...)" << endl;
        }
        MPI_Finalize();
        exit(1);
    }
    
    // Проверяем, что размер матрицы делится на q
    if (N % q != 0) {
        if (rank == 0) {
            cerr << "Error: Matrix size must be divisible by sqrt(num_processes)" << endl;
        }
        MPI_Finalize();
        exit(1);
    }
    
    int block_size = N / q;
    
    // Координаты процесса в сетке
    int row_coord = rank / q;
    int col_coord = rank % q;
    
    // Создаем коммуникаторы для строк и столбцов
    MPI_Comm row_comm, col_comm;
    MPI_Comm_split(MPI_COMM_WORLD, row_coord, col_coord, &row_comm);
    MPI_Comm_split(MPI_COMM_WORLD, col_coord, row_coord, &col_comm);
    
    // Локальные блоки
    vector<double> local_A(block_size * block_size);
    vector<double> local_B(block_size * block_size);
    vector<double> local_C(block_size * block_size, 0.0);
    vector<double> temp_A(block_size * block_size);
    
    // Процесс 0 генерирует и распределяет данные
    vector<double> A, B;
    if (rank == 0) {
        A.resize(N * N);
        B.resize(N * N);
        generate_matrix(A, N, seed);
        generate_matrix(B, N, seed + 1);
    }
    
    // Распределяем блоки матриц A и B
    vector<double> sendbuf_A, sendbuf_B;
    if (rank == 0) {
        sendbuf_A.resize(N * N);
        sendbuf_B.resize(N * N);
        
        // Переупорядочиваем данные для scatter
        for (int proc = 0; proc < size; ++proc) {
            int pr = proc / q;
            int pc = proc % q;
            for (int i = 0; i < block_size; ++i) {
                for (int j = 0; j < block_size; ++j) {
                    int global_i = pr * block_size + i;
                    int global_j = pc * block_size + j;
                    sendbuf_A[proc * block_size * block_size + i * block_size + j] = 
                        A[global_i * N + global_j];
                    sendbuf_B[proc * block_size * block_size + i * block_size + j] = 
                        B[global_i * N + global_j];
                }
            }
        }
    }
    
    double start_time = MPI_Wtime();
    
    MPI_Scatter(
        sendbuf_A.data(), block_size * block_size, MPI_DOUBLE,
        local_A.data(), block_size * block_size, MPI_DOUBLE,
        0, MPI_COMM_WORLD
    );
    
    MPI_Scatter(
        sendbuf_B.data(), block_size * block_size, MPI_DOUBLE,
        local_B.data(), block_size * block_size, MPI_DOUBLE,
        0, MPI_COMM_WORLD
    );
    
    // Алгоритм Фокса
    for (int stage = 0; stage < q; ++stage) {
        // Определяем источник для broadcast в строке
        int bcast_root = (row_coord + stage) % q;
        
        if (col_coord == bcast_root) {
            copy(local_A.begin(), local_A.end(), temp_A.begin());
        }
        
        // Broadcast блока A вдоль строки
        MPI_Bcast(temp_A.data(), block_size * block_size, MPI_DOUBLE, 
                  bcast_root, row_comm);
        
        // Локальное умножение матриц
        for (int i = 0; i < block_size; ++i) {
            for (int j = 0; j < block_size; ++j) {
                for (int k = 0; k < block_size; ++k) {
                    local_C[i * block_size + j] += 
                        temp_A[i * block_size + k] * local_B[k * block_size + j];
                }
            }
        }
        
        // Циклический сдвиг блоков B вверх по столбцу
        int send_to = (row_coord - 1 + q) % q;
        int recv_from = (row_coord + 1) % q;
        
        vector<double> temp_B(block_size * block_size);
        MPI_Sendrecv(
            local_B.data(), block_size * block_size, MPI_DOUBLE, send_to, 0,
            temp_B.data(), block_size * block_size, MPI_DOUBLE, recv_from, 0,
            col_comm, MPI_STATUS_IGNORE
        );
        
        local_B = temp_B;
    }
    
    // Собираем результат
    vector<double> recvbuf_C;
    if (rank == 0) {
        recvbuf_C.resize(N * N);
    }
    
    MPI_Gather(
        local_C.data(), block_size * block_size, MPI_DOUBLE,
        recvbuf_C.data(), block_size * block_size, MPI_DOUBLE,
        0, MPI_COMM_WORLD
    );
    
    double end_time = MPI_Wtime();
    
    if (rank == 0) {
        // Переупорядочиваем результат
        vector<double> C(N * N);
        for (int proc = 0; proc < size; ++proc) {
            int pr = proc / q;
            int pc = proc % q;
            for (int i = 0; i < block_size; ++i) {
                for (int j = 0; j < block_size; ++j) {
                    int global_i = pr * block_size + i;
                    int global_j = pc * block_size + j;
                    C[global_i * N + global_j] = 
                        recvbuf_C[proc * block_size * block_size + i * block_size + j];
                }
            }
        }
        
        double checksum = compute_checksum(C, N);
        cout << fixed << setprecision(17) << checksum << " ";
        cout << fixed << setprecision(17) << (end_time - start_time) << endl;
    }
    
    MPI_Comm_free(&row_comm);
    MPI_Comm_free(&col_comm);
}

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);
    
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    // Проверка аргументов
    if (argc < 3 || argc > 4) {
        if (rank == 0) {
            cerr << "Usage: " << argv[0] << " <algorithm> <matrix_size> [seed]" << endl;
            cerr << "  algorithm: 'stripe' or 'fox'" << endl;
            cerr << "  matrix_size: size of square matrices (N x N)" << endl;
            cerr << "  seed: (optional) random seed (default: 42)" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    string algorithm = argv[1];
    int N = atoi(argv[2]);
    unsigned int seed = (argc == 4) ? atoi(argv[3]) : 42;
    
    if (N <= 0) {
        if (rank == 0) {
            cerr << "Error: matrix_size must be positive" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    if (algorithm == "stripe") {
        stripe_matrix_multiply(rank, size, N, seed);
    } else if (algorithm == "fox") {
        fox_matrix_multiply(rank, size, N, seed);
    } else {
        if (rank == 0) {
            cerr << "Error: Unknown algorithm '" << algorithm << "'" << endl;
            cerr << "Available algorithms: 'stripe', 'fox'" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    MPI_Finalize();
    return 0;
}