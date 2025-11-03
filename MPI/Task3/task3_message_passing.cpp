/**
 * Task 3: Измерение времени передачи данных между процессами (MPI Ping-Pong)
 * 
 * Программа измеряет детальные характеристики передачи данных между двумя процессами.
 * Собирает расширенные метрики для анализа производительности.
 * 
 * Формат входного файла:
 * Строка 1: размер сообщения в байтах
 * Строка 2: пара номеров процессов (например: 0 16)
 * Строка 3: количество итераций
 * 
 * Пример файла:
 * 10000
 * 0 16
 * 1000
 * 
 * Использование:
 *   mpirun -np 128 ./bin/task3_message_passing <input_file>
 * 
 * Примечание: Программа всегда запускается на всех 128 ядрах для изоляции.
 * 
 * Выход (только первый процесс из пары, CSV формат):
 *   message_size,proc1,proc2,location,num_iterations,total_time,avg_rtt,min_rtt,max_rtt,bandwidth_bytes_per_sec,latency_us
 * 
 * Где:
 *   - message_size: размер сообщения в байтах
 *   - proc1, proc2: номера процессов
 *   - location: "same_node" или "diff_node"
 *   - num_iterations: количество итераций
 *   - total_time: общее время в секундах
 *   - avg_rtt: среднее время round-trip в секундах
 *   - min_rtt: минимальное время round-trip в секундах
 *   - max_rtt: максимальное время round-trip в секундах
 *   - bandwidth_bytes_per_sec: пропускная способность в байтах/сек
 *   - latency_us: односторонняя задержка в микросекундах
 */

#include <mpi.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <cstdint>
#include <algorithm>
#include <limits>
#include <cmath>

using namespace std;

// Определяем расположение процессов (на одном узле или на разных)
string determine_location(int proc1, int proc2) {
    // Предполагаем, что на каждом узле 16 процессов (0-15, 16-31, 32-47, ...)
    const int PROCS_PER_NODE = 16;
    int node1 = proc1 / PROCS_PER_NODE;
    int node2 = proc2 / PROCS_PER_NODE;
    
    return (node1 == node2) ? "same_node" : "diff_node";
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int worldSize = 1;
    int worldRank = 0;
    MPI_Comm_size(MPI_COMM_WORLD, &worldSize);
    MPI_Comm_rank(MPI_COMM_WORLD, &worldRank);

    // Проверка аргументов
    if (argc != 2) {
        if (worldRank == 0) {
            cerr << "Usage: " << argv[0] << " <input_file>" << endl;
        }
        MPI_Finalize();
        return 1;
    }

    string filename = argv[1];
    int64_t messageSizeBytes = 0;
    int proc1 = -1;
    int proc2 = -1;
    int numIterations = 0;

    // Процесс 0 читает конфигурацию из файла
    if (worldRank == 0) {
        ifstream file(filename);
        if (!file.is_open()) {
            cerr << "Error: Cannot open file " << filename << endl;
            messageSizeBytes = -1;
        } else {
            string line;
            
            // Читаем размер сообщения
            if (getline(file, line)) {
                messageSizeBytes = stoll(line);
            }
            
            // Читаем пару процессов
            if (getline(file, line)) {
                istringstream iss(line);
                iss >> proc1 >> proc2;
            }
            
            // Читаем количество итераций
            if (getline(file, line)) {
                numIterations = atoi(line.c_str());
            }
            
            file.close();
            
            // Валидация
            if (messageSizeBytes < 0 || proc1 < 0 || proc2 < 0 || 
                proc1 >= worldSize || proc2 >= worldSize || proc1 == proc2 || 
                numIterations <= 0) {
                cerr << "Error: Invalid configuration in file" << endl;
                messageSizeBytes = -1;
            }
        }
    }

    // Рассылаем конфигурацию всем процессам
    MPI_Bcast(&messageSizeBytes, 1, MPI_INT64_T, 0, MPI_COMM_WORLD);
    
    if (messageSizeBytes < 0) {
        MPI_Finalize();
        return 1;
    }
    
    MPI_Bcast(&proc1, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&proc2, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&numIterations, 1, MPI_INT, 0, MPI_COMM_WORLD);

    // Проверяем, участвует ли текущий процесс в ping-pong
    bool isParticipant = (worldRank == proc1 || worldRank == proc2);
    
    if (!isParticipant) {
        // Процесс не участвует в обмене, просто завершаемся
        MPI_Finalize();
        return 0;
    }

    // Определяем расположение процессов
    string location = determine_location(proc1, proc2);

    // Подготовка буферов
    const int64_t messageSizeSafe = (messageSizeBytes < 0) ? 0 : messageSizeBytes;
    const size_t bufferSize = static_cast<size_t>(messageSizeSafe);
    
    vector<char> sendBuffer(bufferSize, 'x');
    vector<char> recvBuffer(bufferSize, 0);
    
    // Массив для хранения времени каждой итерации
    vector<double> rttTimes;
    rttTimes.reserve(numIterations);

    // Warm-up фаза
    const int warmUpIterations = min(10, numIterations);
    MPI_Barrier(MPI_COMM_WORLD);
    
    for (int iter = 0; iter < warmUpIterations; ++iter) {
        if (worldRank == proc1) {
            MPI_Send(sendBuffer.data(), static_cast<int>(bufferSize), MPI_CHAR, proc2, 100, MPI_COMM_WORLD);
            MPI_Recv(recvBuffer.data(), static_cast<int>(bufferSize), MPI_CHAR, proc2, 101, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }
        else if (worldRank == proc2) {
            MPI_Recv(recvBuffer.data(), static_cast<int>(bufferSize), MPI_CHAR, proc1, 100, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            MPI_Send(sendBuffer.data(), static_cast<int>(bufferSize), MPI_CHAR, proc1, 101, MPI_COMM_WORLD);
        }
    }

    // Основные измерения с детальным сбором времени
    MPI_Barrier(MPI_COMM_WORLD);
    const double timeStart = MPI_Wtime();

    for (int iter = 0; iter < numIterations; ++iter) {
        double iterStart = MPI_Wtime();
        
        if (worldRank == proc1) {
            MPI_Send(sendBuffer.data(), static_cast<int>(bufferSize), MPI_CHAR, proc2, 100, MPI_COMM_WORLD);
            MPI_Recv(recvBuffer.data(), static_cast<int>(bufferSize), MPI_CHAR, proc2, 101, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }
        else if (worldRank == proc2) {
            MPI_Recv(recvBuffer.data(), static_cast<int>(bufferSize), MPI_CHAR, proc1, 100, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            MPI_Send(sendBuffer.data(), static_cast<int>(bufferSize), MPI_CHAR, proc1, 101, MPI_COMM_WORLD);
        }
        
        double iterEnd = MPI_Wtime();
        
        // Только proc1 собирает статистику
        if (worldRank == proc1) {
            rttTimes.push_back(iterEnd - iterStart);
        }
    }

    MPI_Barrier(MPI_COMM_WORLD);
    const double timeEnd = MPI_Wtime();

    // Расчет метрик (только первый процесс из пары)
    if (worldRank == proc1) {
        const double totalTimeSeconds = timeEnd - timeStart;
        
        // Вычисляем статистику по RTT
        double avgRTT = 0.0;
        double minRTT = numeric_limits<double>::max();
        double maxRTT = numeric_limits<double>::min();
        
        for (double rtt : rttTimes) {
            avgRTT += rtt;
            minRTT = min(minRTT, rtt);
            maxRTT = max(maxRTT, rtt);
        }
        avgRTT /= numIterations;
        
        // Bandwidth: односторонняя пропускная способность
        // RTT включает отправку и получение, поэтому делим на 2
        double bandwidthBytesPerSec = 0.0;
        if (avgRTT > 0.0 && bufferSize > 0) {
            bandwidthBytesPerSec = static_cast<double>(bufferSize) / (avgRTT * 0.5);
        }
        
        // Latency: односторонняя задержка в микросекундах
        // Для малых сообщений latency ≈ RTT/2
        double latencyMicroseconds = (avgRTT * 0.5) * 1e6;
        
        // Вывод результатов в CSV формате
        // Формат: message_size,proc1,proc2,location,num_iterations,total_time,avg_rtt,min_rtt,max_rtt,bandwidth_bytes_per_sec,latency_us
        cout << bufferSize << ","
             << proc1 << ","
             << proc2 << ","
             << location << ","
             << numIterations << ","
             << fixed << setprecision(6) << totalTimeSeconds << ","
             << fixed << setprecision(9) << avgRTT << ","
             << fixed << setprecision(9) << minRTT << ","
             << fixed << setprecision(9) << maxRTT << ","
             << fixed << setprecision(3) << bandwidthBytesPerSec << ","
             << fixed << setprecision(3) << latencyMicroseconds << endl;
    }

    MPI_Finalize();
    return 0;
}