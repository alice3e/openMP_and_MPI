/**
 * Task 9: Прямоугольная решетка процессов с коммуникаторами (MPI)
 * 
 * Программа создает прямоугольную решетку процессов и коммуникаторы для:
 * 1. Всех процессов (MPI_COMM_WORLD)
 * 2. Каждой строки решетки
 * 3. Каждого столбца решетки
 * 
 * Затем выполняет коллективные операции и сравнивает время выполнения.
 * 
 * Использование:
 *   mpirun -np <N> ./bin/task9_grid_communicators <operation> <data_size> <num_iterations>
 * 
 * Параметры:
 *   operation: broadcast | reduce | allreduce | alltoall
 *   data_size: размер данных для операции (в doubles)
 *   num_iterations: количество итераций для усреднения
 * 
 * Выход:
 *   <world_time> <row_time> <col_time>
 */

#include <mpi.h>
#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <iomanip>
#include <cstdlib>

using namespace std;

/**
 * Вычисляет оптимальные размеры решетки для данного числа процессов
 * Старается сделать решетку максимально квадратной
 */
void compute_grid_dims(int size, int& rows, int& cols) {
    // Ищем наибольший делитель, близкий к sqrt(size)
    int sqrt_size = static_cast<int>(sqrt(size));
    
    for (int i = sqrt_size; i >= 1; i--) {
        if (size % i == 0) {
            rows = i;
            cols = size / i;
            return;
        }
    }
    
    // Если не нашли делитель (простое число), делаем линейную решетку
    rows = 1;
    cols = size;
}

/**
 * Выполняет коллективную операцию broadcast
 */
double perform_broadcast(MPI_Comm comm, vector<double>& data, int num_iterations, int rank_in_comm) {
    int root = 0;
    double total_time = 0.0;
    
    for (int iter = 0; iter < num_iterations; iter++) {
        MPI_Barrier(comm);
        double start_time = MPI_Wtime();
        
        MPI_Bcast(data.data(), data.size(), MPI_DOUBLE, root, comm);
        
        MPI_Barrier(comm);
        double end_time = MPI_Wtime();
        
        total_time += (end_time - start_time);
    }
    
    return total_time / num_iterations;
}

/**
 * Выполняет коллективную операцию reduce
 */
double perform_reduce(MPI_Comm comm, vector<double>& data, int num_iterations, int rank_in_comm) {
    int root = 0;
    vector<double> result(data.size());
    double total_time = 0.0;
    
    for (int iter = 0; iter < num_iterations; iter++) {
        MPI_Barrier(comm);
        double start_time = MPI_Wtime();
        
        MPI_Reduce(data.data(), result.data(), data.size(), MPI_DOUBLE, MPI_SUM, root, comm);
        
        MPI_Barrier(comm);
        double end_time = MPI_Wtime();
        
        total_time += (end_time - start_time);
    }
    
    return total_time / num_iterations;
}

/**
 * Выполняет коллективную операцию allreduce
 */
double perform_allreduce(MPI_Comm comm, vector<double>& data, int num_iterations, int rank_in_comm) {
    vector<double> result(data.size());
    double total_time = 0.0;
    
    for (int iter = 0; iter < num_iterations; iter++) {
        MPI_Barrier(comm);
        double start_time = MPI_Wtime();
        
        MPI_Allreduce(data.data(), result.data(), data.size(), MPI_DOUBLE, MPI_SUM, comm);
        
        MPI_Barrier(comm);
        double end_time = MPI_Wtime();
        
        total_time += (end_time - start_time);
    }
    
    return total_time / num_iterations;
}

/**
 * Выполняет коллективную операцию alltoall
 */
double perform_alltoall(MPI_Comm comm, vector<double>& data, int num_iterations, int rank_in_comm) {
    int comm_size;
    MPI_Comm_size(comm, &comm_size);
    
    // Для alltoall каждый процесс отправляет data_size/comm_size элементов каждому процессу
    int elements_per_proc = data.size() / comm_size;
    if (elements_per_proc == 0) elements_per_proc = 1;
    
    vector<double> sendbuf(elements_per_proc * comm_size);
    vector<double> recvbuf(elements_per_proc * comm_size);
    
    // Инициализируем данные
    for (size_t i = 0; i < sendbuf.size(); i++) {
        sendbuf[i] = data[i % data.size()];
    }
    
    double total_time = 0.0;
    
    for (int iter = 0; iter < num_iterations; iter++) {
        MPI_Barrier(comm);
        double start_time = MPI_Wtime();
        
        MPI_Alltoall(sendbuf.data(), elements_per_proc, MPI_DOUBLE,
                     recvbuf.data(), elements_per_proc, MPI_DOUBLE, comm);
        
        MPI_Barrier(comm);
        double end_time = MPI_Wtime();
        
        total_time += (end_time - start_time);
    }
    
    return total_time / num_iterations;
}

int main(int argc, char* argv[]) {
    // Инициализация MPI
    MPI_Init(&argc, &argv);
    
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    // Проверка аргументов командной строки
    if (argc != 4) {
        if (rank == 0) {
            cerr << "Usage: " << argv[0] << " <operation> <data_size> <num_iterations>" << endl;
            cerr << "  operation: broadcast | reduce | allreduce | alltoall" << endl;
            cerr << "  data_size: size of data in doubles" << endl;
            cerr << "  num_iterations: number of iterations for averaging" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    string operation = argv[1];
    int data_size = atoi(argv[2]);
    int num_iterations = atoi(argv[3]);
    
    // Валидация параметров
    if (data_size <= 0 || num_iterations <= 0) {
        if (rank == 0) {
            cerr << "Error: data_size and num_iterations must be positive" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    if (operation != "broadcast" && operation != "reduce" && 
        operation != "allreduce" && operation != "alltoall") {
        if (rank == 0) {
            cerr << "Error: operation must be broadcast, reduce, allreduce, or alltoall" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    // Вычисляем размеры решетки
    int rows, cols;
    compute_grid_dims(size, rows, cols);
    
    if (rank == 0) {
        cerr << "Grid dimensions: " << rows << " x " << cols << " = " << size << " processes" << endl;
    }
    
    // Вычисляем позицию процесса в решетке
    int my_row = rank / cols;
    int my_col = rank % cols;
    
    // Создаем коммуникаторы для строк
    MPI_Comm row_comm;
    MPI_Comm_split(MPI_COMM_WORLD, my_row, my_col, &row_comm);
    
    // Создаем коммуникаторы для столбцов
    MPI_Comm col_comm;
    MPI_Comm_split(MPI_COMM_WORLD, my_col, my_row, &col_comm);
    
    // Получаем ранги в новых коммуникаторах
    int row_rank, col_rank;
    MPI_Comm_rank(row_comm, &row_rank);
    MPI_Comm_rank(col_comm, &col_rank);
    
    // Создаем тестовые данные
    vector<double> data(data_size);
    for (int i = 0; i < data_size; i++) {
        data[i] = rank * 1.0 + i * 0.1;
    }
    
    // Выполняем операцию на всех трех коммуникаторах
    double world_time = 0.0;
    double row_time = 0.0;
    double col_time = 0.0;
    
    if (operation == "broadcast") {
        world_time = perform_broadcast(MPI_COMM_WORLD, data, num_iterations, rank);
        row_time = perform_broadcast(row_comm, data, num_iterations, row_rank);
        col_time = perform_broadcast(col_comm, data, num_iterations, col_rank);
    } else if (operation == "reduce") {
        world_time = perform_reduce(MPI_COMM_WORLD, data, num_iterations, rank);
        row_time = perform_reduce(row_comm, data, num_iterations, row_rank);
        col_time = perform_reduce(col_comm, data, num_iterations, col_rank);
    } else if (operation == "allreduce") {
        world_time = perform_allreduce(MPI_COMM_WORLD, data, num_iterations, rank);
        row_time = perform_allreduce(row_comm, data, num_iterations, row_rank);
        col_time = perform_allreduce(col_comm, data, num_iterations, col_rank);
    } else if (operation == "alltoall") {
        world_time = perform_alltoall(MPI_COMM_WORLD, data, num_iterations, rank);
        row_time = perform_alltoall(row_comm, data, num_iterations, row_rank);
        col_time = perform_alltoall(col_comm, data, num_iterations, col_rank);
    }
    
    // Процесс 0 выводит результаты
    if (rank == 0) {
        // Формат вывода: <world_time> <row_time> <col_time>
        cout << fixed << setprecision(17) << world_time << " ";
        cout << fixed << setprecision(17) << row_time << " ";
        cout << fixed << setprecision(17) << col_time << endl;
    }
    
    // Освобождаем коммуникаторы
    MPI_Comm_free(&row_comm);
    MPI_Comm_free(&col_comm);
    
    // Завершение MPI
    MPI_Finalize();
    return 0;
}