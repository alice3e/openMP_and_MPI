/**
 * Task 2: Вычисление скалярного произведения двух векторов (MPI)
 * 
 * Программа распределяет два вектора между процессами и вычисляет
 * их скалярное произведение используя параллельные вычисления с помощью MPI.
 * 
 * Алгоритм:
 * 1. Процесс 0 читает два вектора из файла
 * 2. Данные распределяются между всеми процессами (MPI_Scatter)
 * 3. Каждый процесс вычисляет частичное скалярное произведение своих частей
 * 4. Результаты суммируются через MPI_Reduce
 * 5. Процесс 0 выводит результат
 * 
 * Использование:
 *   mpirun -np <N> ./bin/task2_vector_multiply <input_file>
 * 
 * Формат входного файла:
 *   Первая строка: вектор A (числа через пробел)
 *   Вторая строка: вектор B (числа через пробел)
 * 
 * Выход:
 *   <dot_product> <execution_time>
 */

#include <mpi.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <sstream>
#include <cstdlib>
#include <iomanip>

using namespace std;

/**
 * Читает два вектора из файла
 * @param filename Путь к файлу
 * @param vector_a Первый вектор
 * @param vector_b Второй вектор
 * @return true если успешно, false если ошибка
 */
bool read_vectors_from_file(const string& filename, vector<double>& vector_a, vector<double>& vector_b) {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Error: Cannot open file " << filename << endl;
        return false;
    }
    
    string line;
    
    // Читаем первую строку (вектор A)
    if (!getline(file, line)) {
        cerr << "Error: Cannot read first vector" << endl;
        return false;
    }
    
    istringstream iss_a(line);
    double value;
    while (iss_a >> value) {
        vector_a.push_back(value);
    }
    
    // Читаем вторую строку (вектор B)
    if (!getline(file, line)) {
        cerr << "Error: Cannot read second vector" << endl;
        return false;
    }
    
    istringstream iss_b(line);
    while (iss_b >> value) {
        vector_b.push_back(value);
    }
    
    file.close();
    
    // Проверка размеров
    if (vector_a.empty() || vector_b.empty()) {
        cerr << "Error: One or both vectors are empty" << endl;
        return false;
    }
    
    if (vector_a.size() != vector_b.size()) {
        cerr << "Error: Vectors have different sizes: " 
             << vector_a.size() << " vs " << vector_b.size() << endl;
        return false;
    }
    
    return true;
}

/**
 * Вычисляет скалярное произведение двух векторов
 * @param a Первый вектор
 * @param b Второй вектор
 * @return Скалярное произведение
 */
double compute_dot_product(const vector<double>& a, const vector<double>& b) {
    double result = 0.0;
    for (size_t i = 0; i < a.size(); ++i) {
        result += a[i] * b[i];
    }
    return result;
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
    vector<double> full_vector_a, full_vector_b;
    int total_size = 0;
    
    // Процесс 0 читает данные из файла
    if (rank == 0) {
        if (!read_vectors_from_file(filename, full_vector_a, full_vector_b)) {
            // Сообщаем всем процессам об ошибке
            total_size = -1;
            MPI_Bcast(&total_size, 1, MPI_INT, 0, MPI_COMM_WORLD);
            MPI_Finalize();
            return 1;
        }
        total_size = full_vector_a.size();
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
    
    // Локальные буферы для данных
    vector<double> local_a(local_size);
    vector<double> local_b(local_size);
    
    // Начинаем измерение времени ПОСЛЕ загрузки данных
    double start_time = MPI_Wtime();
    
    // Распределяем вектор A между процессами
    MPI_Scatterv(
        full_vector_a.data(),  // sendbuf
        sendcounts.data(),     // sendcounts
        displs.data(),         // displs
        MPI_DOUBLE,            // sendtype
        local_a.data(),        // recvbuf
        local_size,            // recvcount
        MPI_DOUBLE,            // recvtype
        0,                     // root
        MPI_COMM_WORLD         // comm
    );
    
    // Распределяем вектор B между процессами
    MPI_Scatterv(
        full_vector_b.data(),  // sendbuf
        sendcounts.data(),     // sendcounts
        displs.data(),         // displs
        MPI_DOUBLE,            // sendtype
        local_b.data(),        // recvbuf
        local_size,            // recvcount
        MPI_DOUBLE,            // recvtype
        0,                     // root
        MPI_COMM_WORLD         // comm
    );
    
    // Каждый процесс вычисляет частичное скалярное произведение
    double local_dot_product = compute_dot_product(local_a, local_b);
    
    // Собираем глобальное скалярное произведение
    double global_dot_product;
    MPI_Reduce(
        &local_dot_product,    // sendbuf
        &global_dot_product,   // recvbuf
        1,                     // count
        MPI_DOUBLE,            // datatype
        MPI_SUM,               // op
        0,                     // root
        MPI_COMM_WORLD         // comm
    );
    
    // Заканчиваем измерение времени
    double end_time = MPI_Wtime();
    double elapsed_time = end_time - start_time;
    
    // Процесс 0 выводит результат
    if (rank == 0) {
        // Формат вывода: <результат> <время>
        cout << fixed << setprecision(17) << global_dot_product << " ";
        cout << fixed << setprecision(17) << elapsed_time << endl;
    }
    
    // Завершение MPI
    MPI_Finalize();
    return 0;
}