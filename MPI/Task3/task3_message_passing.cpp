/**
 * Task 3: Измерение времени передачи данных между процессами (MPI Ring)
 * 
 * Программа измеряет зависимость времени выполнения операции передачи данных
 * от длины сообщения. Процессы обмениваются сообщениями по кольцу.
 * 
 * Формат входного файла:
 * Строка 1: размер сообщения в байтах (1 символ = 1 байт)
 * Строка 2: последовательность процессов для передачи (ring topology)
 * Строка 3: количество итераций
 * 
 * Пример файла:
 * 10000
 * 0 16 32 48
 * 1000
 * 
 * Это означает: сообщение 10000 байт передается по кольцу
 * 0 -> 16 -> 32 -> 48 -> 0 -> 16 -> ... (1000 раз)
 * 
 * Использование:
 *   mpirun -np <N> ./bin/task3_message_passing <input_file>
 * 
 * Выход (только процесс 0):
 *   <bandwidth_mbps> <avg_time_per_iteration>
 */

#include <mpi.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <sstream>
#include <cstdlib>
#include <iomanip>
#include <algorithm>

using namespace std;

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
    int message_size = 0;
    vector<int> ring_topology;
    int num_iterations = 0;
    
    // Процесс 0 читает конфигурацию из файла
    if (rank == 0) {
        ifstream file(filename);
        if (!file.is_open()) {
            cerr << "Error: Cannot open file " << filename << endl;
            message_size = -1;
        } else {
            string line;
            
            // Читаем размер сообщения
            if (getline(file, line)) {
                message_size = atoi(line.c_str());
            }
            
            // Читаем топологию кольца
            if (getline(file, line)) {
                istringstream iss(line);
                int proc;
                while (iss >> proc) {
                    ring_topology.push_back(proc);
                }
            }
            
            // Читаем количество итераций
            if (getline(file, line)) {
                num_iterations = atoi(line.c_str());
            }
            
            file.close();
            
            // Валидация
            if (message_size <= 0 || ring_topology.empty() || num_iterations <= 0) {
                cerr << "Error: Invalid configuration in file" << endl;
                message_size = -1;
            }
        }
    }
    
    // Рассылаем конфигурацию всем процессам
    MPI_Bcast(&message_size, 1, MPI_INT, 0, MPI_COMM_WORLD);
    
    if (message_size < 0) {
        MPI_Finalize();
        return 1;
    }
    
    // Рассылаем размер топологии
    int topology_size = ring_topology.size();
    MPI_Bcast(&topology_size, 1, MPI_INT, 0, MPI_COMM_WORLD);
    
    // Рассылаем топологию
    if (rank != 0) {
        ring_topology.resize(topology_size);
    }
    MPI_Bcast(ring_topology.data(), topology_size, MPI_INT, 0, MPI_COMM_WORLD);
    
    // Рассылаем количество итераций
    MPI_Bcast(&num_iterations, 1, MPI_INT, 0, MPI_COMM_WORLD);
    
    // Проверяем, участвует ли текущий процесс в кольце
    bool is_in_ring = find(ring_topology.begin(), ring_topology.end(), rank) != ring_topology.end();
    
    if (!is_in_ring) {
        // Процесс не участвует в передаче, просто завершаемся
        MPI_Finalize();
        return 0;
    }
    
    // Находим позицию текущего процесса в кольце
    int my_position = -1;
    for (size_t i = 0; i < ring_topology.size(); ++i) {
        if (ring_topology[i] == rank) {
            my_position = i;
            break;
        }
    }
    
    // Определяем следующий процесс в кольце
    int next_position = (my_position + 1) % ring_topology.size();
    int next_rank = ring_topology[next_position];
    
    // Определяем предыдущий процесс в кольце
    int prev_position = (my_position - 1 + ring_topology.size()) % ring_topology.size();
    int prev_rank = ring_topology[prev_position];
    
    // Создаем буфер для сообщения
    vector<char> buffer(message_size);
    
    // Заполняем буфер данными (только первый процесс в кольце)
    if (rank == ring_topology[0]) {
        for (int i = 0; i < message_size; ++i) {
            buffer[i] = 'A' + (i % 26);
        }
    }
    
    // Синхронизация перед началом измерений
    MPI_Barrier(MPI_COMM_WORLD);
    
    double start_time = MPI_Wtime();
    
    // Выполняем передачу по кольцу num_iterations раз
    for (int iter = 0; iter < num_iterations; ++iter) {
        if (rank == ring_topology[0]) {
            // Первый процесс в кольце: отправляет, затем получает
            MPI_Send(buffer.data(), message_size, MPI_CHAR, next_rank, 0, MPI_COMM_WORLD);
            MPI_Recv(buffer.data(), message_size, MPI_CHAR, prev_rank, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        } else {
            // Остальные процессы: получают, затем отправляют
            MPI_Recv(buffer.data(), message_size, MPI_CHAR, prev_rank, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            MPI_Send(buffer.data(), message_size, MPI_CHAR, next_rank, 0, MPI_COMM_WORLD);
        }
    }
    
    double end_time = MPI_Wtime();
    double elapsed_time = end_time - start_time;
    
    // Только первый процесс в кольце выводит результаты
    if (rank == ring_topology[0]) {
        // Вычисляем среднее время на одну итерацию
        double avg_time_per_iteration = elapsed_time / num_iterations;
        
        // Вычисляем пропускную способность (bandwidth) в MB/s
        // Сообщение проходит через все процессы в кольце
        int num_hops = ring_topology.size();
        double total_data_transferred = (double)message_size * num_hops * num_iterations;
        double bandwidth_mbps = (total_data_transferred / (1024.0 * 1024.0)) / elapsed_time;
        
        // Выводим результаты в формате: <bandwidth_mbps> <avg_time_per_iteration>
        cout << fixed << setprecision(17);
        cout << bandwidth_mbps << " ";
        cout << avg_time_per_iteration << endl;
    }
    
    // Завершение MPI
    MPI_Finalize();
    return 0;
}