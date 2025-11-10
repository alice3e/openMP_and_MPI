// OpenMP/Task6/task6_for_cycles.cpp
// export LDFLAGS="-L$(brew --prefix libomp)/lib"
// export CPPFLAGS="-I$(brew --prefix libomp)/include"
// clang++ -std=c++17 -O3 -Wall $CPPFLAGS -Xpreprocessor -fopenmp task6_for_cycles.cpp -o bin/task6_for_cycles_clang $LDFLAGS -lomp

// для запуска
// ./bin/task6_for_cycles_clang ./data/for_1000_static.txt

#include <iostream>
#include <fstream>
#include <string>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <omp.h>

void print_usage() {
    std::cerr << "Usage: ./program_name <path_to_input_file>" << std::endl;
    std::cerr << "Input file format:" << std::endl;
    std::cerr << "  Line 1: N (number of iterations)" << std::endl;
    std::cerr << "  Line 2: schedule_type (static, dynamic, or guided)" << std::endl;
    std::cerr << "  Line 3: chunk_size (integer, 0 for default)" << std::endl;
}

// Функция для выполнения вычислительной работы
// Имитирует неравномерную нагрузку через случайные вычисления
double do_work(int work_amount) {
    double result = 0.0;
    for (int j = 0; j < work_amount; j++) {
        // Выполняем сложные вычисления
        result += std::sin(j * 0.001) * std::cos(j * 0.001);
        result += std::sqrt(std::abs(result) + 1.0);
        result = std::fmod(result, 1000.0);
    }
    return result;
}

int main(int argc, char* argv[]) {
    // Этап 1: Чтение параметров из файла
    if (argc != 2) {
        print_usage();
        return 1;
    }
    
    std::string filename = argv[1];
    std::ifstream input_file(filename);
    
    if (!input_file.is_open()) {
        std::cerr << "Error: Could not open file " << filename << std::endl;
        return 1;
    }

    int N;
    std::string schedule_type;
    int chunk_size;

    input_file >> N >> schedule_type >> chunk_size;
    input_file.close();

    if (N <= 0) {
        std::cerr << "Error: N must be positive" << std::endl;
        return 1;
    }

    if (schedule_type != "static" && schedule_type != "dynamic" && schedule_type != "guided") {
        std::cerr << "Error: schedule_type must be 'static', 'dynamic', or 'guided'" << std::endl;
        return 1;
    }

    // Этап 2: Инициализация генератора случайных чисел
    // Используем фиксированный seed для воспроизводимости результатов
    srand(42);

    // Предварительно генерируем массив нагрузок для каждой итерации
    // Это гарантирует одинаковую нагрузку для всех режимов schedule
    int* work_loads = new int[N];
    for (int i = 0; i < N; i++) {
        // Случайная нагрузка от 1 до 10000 + постепенный рост
        work_loads[i] = (rand() % 10000) + 1 + (10*i);
    }

    // Этап 3: Выполнение параллельных вычислений
    double total_result = 0.0;
    double start_time = omp_get_wtime();

    // Применяем соответствующий schedule
    if (schedule_type == "static") {
        if (chunk_size > 0) {
            #pragma omp parallel for schedule(static, chunk_size) reduction(+:total_result)
            for (int i = 0; i < N; i++) {
                total_result += do_work(work_loads[i]);
            }
        } else {
            #pragma omp parallel for schedule(static) reduction(+:total_result)
            for (int i = 0; i < N; i++) {
                total_result += do_work(work_loads[i]);
            }
        }
    } else if (schedule_type == "dynamic") {
        if (chunk_size > 0) {
            #pragma omp parallel for schedule(dynamic, chunk_size) reduction(+:total_result)
            for (int i = 0; i < N; i++) {
                total_result += do_work(work_loads[i]);
            }
        } else {
            #pragma omp parallel for schedule(dynamic) reduction(+:total_result)
            for (int i = 0; i < N; i++) {
                total_result += do_work(work_loads[i]);
            }
        }
    } else { // guided
        if (chunk_size > 0) {
            #pragma omp parallel for schedule(guided, chunk_size) reduction(+:total_result)
            for (int i = 0; i < N; i++) {
                total_result += do_work(work_loads[i]);
            }
        } else {
            #pragma omp parallel for schedule(guided) reduction(+:total_result)
            for (int i = 0; i < N; i++) {
                total_result += do_work(work_loads[i]);
            }
        }
    }

    double end_time = omp_get_wtime();
    double elapsed_time_sec = end_time - start_time;

    // Освобождаем память
    delete[] work_loads;

    // Этап 4: Вывод результата в формате "result time"
    std::cout << std::fixed
              << std::setprecision(std::numeric_limits<double>::max_digits10)
              << total_result << " " << elapsed_time_sec
              << std::endl;

    return 0;
}
