// OpenMP/Task7/task7_reduction.cpp
// export LDFLAGS="-L$(brew --prefix libomp)/lib"
// export CPPFLAGS="-I$(brew --prefix libomp)/include"
// clang++ -std=c++17 -O3 -Wall $CPPFLAGS -Xpreprocessor -fopenmp task7_reduction.cpp -o bin/task7_reduction_clang $LDFLAGS -lomp

// для запуска
// ./bin/task7_reduction_clang ./data/reduction_builtin_1e6.txt

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>
#include <omp.h>

void print_usage() {
    std::cerr << "Usage: ./program_name <path_to_input_file>" << std::endl;
    std::cerr << "Input file format:" << std::endl;
    std::cerr << "  Line 1: N (number of elements)" << std::endl;
    std::cerr << "  Line 2: reduction_type (builtin, atomic, critical, lock)" << std::endl;
}

// Встроенная редукция OpenMP
double reduction_builtin(const std::vector<double>& data) {
    double sum = 0.0;
    
    #pragma omp parallel for reduction(+:sum)
    for (size_t i = 0; i < data.size(); i++) {
        sum += data[i];
    }
    
    return sum;
}

// Редукция с использованием атомарных операций
double reduction_atomic(const std::vector<double>& data) {
    double sum = 0.0;
    
    #pragma omp parallel for
    for (size_t i = 0; i < data.size(); i++) {
        #pragma omp atomic
        sum += data[i];
    }
    
    return sum;
}

// Редукция с использованием критической секции
double reduction_critical(const std::vector<double>& data) {
    double sum = 0.0;
    
    #pragma omp parallel for
    for (size_t i = 0; i < data.size(); i++) {
        #pragma omp critical
        {
            sum += data[i];
        }
    }
    
    return sum;
}

// Редукция с использованием замков (locks)
double reduction_lock(const std::vector<double>& data) {
    double sum = 0.0;
    omp_lock_t lock;
    omp_init_lock(&lock);
    
    #pragma omp parallel for
    for (size_t i = 0; i < data.size(); i++) {
        omp_set_lock(&lock);
        sum += data[i];
        omp_unset_lock(&lock);
    }
    
    omp_destroy_lock(&lock);
    return sum;
}

// Оптимизированная редукция с локальными суммами (для сравнения)
// Каждый поток накапливает свою локальную сумму, затем они объединяются
double reduction_local_sums(const std::vector<double>& data) {
    double sum = 0.0;
    
    #pragma omp parallel
    {
        double local_sum = 0.0;
        
        #pragma omp for
        for (size_t i = 0; i < data.size(); i++) {
            local_sum += data[i];
        }
        
        #pragma omp atomic
        sum += local_sum;
    }
    
    return sum;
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

    size_t N;
    std::string reduction_type;

    input_file >> N >> reduction_type;
    input_file.close();

    if (N == 0) {
        std::cerr << "Error: N must be positive" << std::endl;
        return 1;
    }

    if (reduction_type != "builtin" && 
        reduction_type != "atomic" && 
        reduction_type != "critical" && 
        reduction_type != "lock" &&
        reduction_type != "local_sums") {
        std::cerr << "Error: reduction_type must be 'builtin', 'atomic', 'critical', 'lock', or 'local_sums'" << std::endl;
        return 1;
    }

    // Этап 2: Генерация данных
    // Используем фиксированный seed для воспроизводимости
    std::vector<double> data(N);
    srand(42);
    for (size_t i = 0; i < N; i++) {
        data[i] = (rand() % 10000) / 100.0; // Числа от 0 до 99.99
    }

    // Этап 3: Выполнение редукции с измерением времени
    double result = 0.0;
    double start_time = omp_get_wtime();

    if (reduction_type == "builtin") {
        result = reduction_builtin(data);
    } else if (reduction_type == "atomic") {
        result = reduction_atomic(data);
    } else if (reduction_type == "critical") {
        result = reduction_critical(data);
    } else if (reduction_type == "lock") {
        result = reduction_lock(data);
    } else if (reduction_type == "local_sums") {
        result = reduction_local_sums(data);
    }

    double end_time = omp_get_wtime();
    double elapsed_time_sec = end_time - start_time;

    // Этап 4: Вывод результата в формате "result time"
    std::cout << std::fixed
              << std::setprecision(std::numeric_limits<double>::max_digits10)
              << result << " " << elapsed_time_sec
              << std::endl;

    return 0;
}
