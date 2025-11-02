/**
 * Task 1: Поиск минимального значения в векторе (MPI)
 * 
 * Программа распределяет вектор между процессами и находит минимальное значение
 * используя параллельные вычисления с помощью MPI.
 * 
 * Алгоритм:
 * 1. Процесс 0 читает данные из файла
 * 2. Данные распределяются между всеми процессами (MPI_Scatter)
 * 3. Каждый процесс находит минимум в своей части
 * 4. Результаты собираются через MPI_Reduce
 * 5. Процесс 0 выводит результат
 * 
 * Использование:
 *   mpirun -np <N> ./bin/task1_min_vector <input_file>
 * 
 * Выход:
 *   <min_value> <execution_time>
 */

#include <mpi.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <limits>
#include <cstdlib>
#include <iomanip>
#include <algorithm>

using namespace std;

/**
 * Читает вектор чисел из файла
 * @param filename Путь к файлу
 * @param data Вектор для сохранения данных
 * @return true если успешно, false если ошибка
 */
bool read_vector_from_file(const string& filename, vector<double>& data) {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Error: Cannot open file " << filename << endl;
        return false;
    }
    
    double value;
    while (file >> value) {
        data.push_back(value);
    }
    
    file.close();
    
    if (data.empty()) {
        cerr << "Error: File is empty or contains no valid numbers" << endl;
        return false;
    }
    
    return true;
}

/**
 * Находит минимальное значение в векторе
 * @param data Вектор данных
 * @return Минимальное значение
 */
double find_min(const vector<double>& data) {
    if (data.empty()) {
        return numeric_limits<double>::max();
    }
    
    double min_val = data[0];
    for (size_t i = 1; i < data.size(); ++i) {
        if (data[i] < min_val) {
            min_val = data[i];
        }
    }
    
    return min_val;
}

int main(int argc, char* argv[]) {
    // Инициализация MPI
    MPI_Init(&argc, &argv);
    
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    // Проверка аргументов командной строки
    if (argc != 2) {
        if (rank == 0) {
            cerr << "Usage: " << argv[0] << " <input_file>" << endl;
        }
        MPI_Finalize();
        return 1;
    }
    
    string filename = argv[1];
    vector<double> full_data;
    int total_size = 0;
    
    // Процесс 0 читает данные из файла
    if (rank == 0) {
        if (!read_vector_from_file(filename, full_data)) {
            // Сообщаем всем процессам об ошибке
            total_size = -1;
            MPI_Bcast(&total_size, 1, MPI_INT, 0, MPI_COMM_WORLD);
            MPI_Finalize();
            return 1;
        }
        total_size = full_data.size();
    }
    
    // Рассылаем размер данных всем процессам
    MPI_Bcast(&total_size, 1, MPI_INT, 0, MPI_COMM_WORLD);
    
    // Проверка на ошибку чтения
    if (total_size < 0) {
        MPI_Finalize();
        return 1;
    }
    
    // Вычисляем размер блока для каждого процесса
    int base_chunk_size = total_size / size;
    int remainder = total_size % size;
    
    // Размер блока для текущего процесса
    // Первые remainder процессов получают на 1 элемент больше
    int local_size = base_chunk_size + (rank < remainder ? 1 : 0);
    
    // Создаем массивы для scatter
    vector<int> sendcounts(size);
    vector<int> displs(size);
    
    if (rank == 0) {
        int offset = 0;
        for (int i = 0; i < size; ++i) {
            sendcounts[i] = base_chunk_size + (i < remainder ? 1 : 0);
            displs[i] = offset;
            offset += sendcounts[i];
        }
    }
    
    // Локальный буфер для данных
    vector<double> local_data(local_size);
    
    // Начинаем измерение времени ПОСЛЕ загрузки данных
    double start_time = MPI_Wtime();
    
    // Распределяем данные между процессами
    MPI_Scatterv(
        full_data.data(),      // sendbuf (только на процессе 0)
        sendcounts.data(),     // sendcounts
        displs.data(),         // displs
        MPI_DOUBLE,            // sendtype
        local_data.data(),     // recvbuf
        local_size,            // recvcount
        MPI_DOUBLE,            // recvtype
        0,                     // root
        MPI_COMM_WORLD         // comm
    );
    
    // Каждый процесс находит минимум в своей части
    double local_min = find_min(local_data);
    
    // Собираем глобальный минимум
    double global_min;
    MPI_Reduce(
        &local_min,            // sendbuf
        &global_min,           // recvbuf
        1,                     // count
        MPI_DOUBLE,            // datatype
        MPI_MIN,               // op
        0,                     // root
        MPI_COMM_WORLD         // comm
    );
    
    // Заканчиваем измерение времени
    double end_time = MPI_Wtime();
    double elapsed_time = end_time - start_time;
    
    // Процесс 0 выводит результат
    if (rank == 0) {
        // Формат вывода: <результат> <время>
        cout << fixed << setprecision(17) << global_min << " ";
        cout << fixed << setprecision(17) << elapsed_time << endl;
    }
    
    // Завершение MPI
    MPI_Finalize();
    return 0;
}