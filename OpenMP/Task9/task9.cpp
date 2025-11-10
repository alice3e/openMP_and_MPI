// OpenMP/Task9/task9.cpp
// Задача: Поиск максимума среди минимумов строк матрицы
// Сравнение подходов с вложенным и без вложенного параллелизма

// Компиляция:
// export LDFLAGS="-L$(brew --prefix libomp)/lib"
// export CPPFLAGS="-I$(brew --prefix libomp)/include"
// clang++ -std=c++17 -O3 -Wall $CPPFLAGS -Xpreprocessor -fopenmp task9.cpp -o bin/task9_clang $LDFLAGS -lomp

// Запуск:
// ./bin/task9_clang ./data/nested_1000.txt

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <limits>
#include <iomanip>
#include <cstdlib>
#include <ctime>
#include <omp.h>

void print_usage() {
    std::cerr << "Usage: ./program_name <path_to_input_file>" << std::endl;
    std::cerr << "Input file format:" << std::endl;
    std::cerr << "  Line 1: parallelism_type (sequential, no_nested, nested, collapse)" << std::endl;
    std::cerr << "  Line 2: matrix_size (N for NxN matrix)" << std::endl;
}

// Последовательная версия
double find_max_of_row_mins_sequential(const std::vector<std::vector<int>>& matrix, int N) {
    std::vector<int> row_mins(N);
    
    // Находим минимум в каждой строке
    for (int i = 0; i < N; i++) {
        int min_val = matrix[i][0];
        for (int j = 1; j < N; j++) {
            if (matrix[i][j] < min_val) {
                min_val = matrix[i][j];
            }
        }
        row_mins[i] = min_val;
    }
    
    // Находим максимум среди минимумов
    int max_val = row_mins[0];
    for (int i = 1; i < N; i++) {
        if (row_mins[i] > max_val) {
            max_val = row_mins[i];
        }
    }
    
    return max_val;
}

// Версия без вложенного параллелизма
// Параллелим только внешний цикл (по строкам)
double find_max_of_row_mins_no_nested(const std::vector<std::vector<int>>& matrix, int N) {
    std::vector<int> row_mins(N);
    
    // Параллельный поиск минимума в каждой строке
    #pragma omp parallel for
    for (int i = 0; i < N; i++) {
        int min_val = matrix[i][0];
        for (int j = 1; j < N; j++) {
            if (matrix[i][j] < min_val) {
                min_val = matrix[i][j];
            }
        }
        row_mins[i] = min_val;
    }
    
    // Параллельный поиск максимума среди минимумов
    int max_val = row_mins[0];
    #pragma omp parallel for reduction(max:max_val)
    for (int i = 0; i < N; i++) {
        if (row_mins[i] > max_val) {
            max_val = row_mins[i];
        }
    }
    
    return max_val;
}

// Версия с вложенным параллелизмом
// Параллелим и внешний цикл (по строкам), и внутренний (поиск минимума в строке)
double find_max_of_row_mins_nested(const std::vector<std::vector<int>>& matrix, int N) {
    std::vector<int> row_mins(N);
    
    // Включаем вложенный параллелизм (современный API OpenMP 4.5+)
    omp_set_max_active_levels(2);
    
    // Внешний параллельный регион: обработка строк
    #pragma omp parallel for
    for (int i = 0; i < N; i++) {
        int min_val = matrix[i][0];
        
        // Внутренний параллельный регион: поиск минимума в строке
        #pragma omp parallel for reduction(min:min_val)
        for (int j = 0; j < N; j++) {
            if (matrix[i][j] < min_val) {
                min_val = matrix[i][j];
            }
        }
        
        row_mins[i] = min_val;
    }
    
    // Параллельный поиск максимума среди минимумов
    int max_val = row_mins[0];
    #pragma omp parallel for reduction(max:max_val)
    for (int i = 0; i < N; i++) {
        if (row_mins[i] > max_val) {
            max_val = row_mins[i];
        }
    }
    
    return max_val;
}

// Версия с collapse(2)
// Параллелим оба цикла одновременно, затем находим минимумы и максимум
double find_max_of_row_mins_collapse(const std::vector<std::vector<int>>& matrix, int N) {
    std::vector<int> row_mins(N, std::numeric_limits<int>::max());
    
    // Используем collapse для параллелизации обоих циклов
    // Каждый поток будет обрабатывать разные элементы матрицы
    #pragma omp parallel for collapse(2)
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            // Атомарное обновление минимума для строки i
            #pragma omp critical
            {
                if (matrix[i][j] < row_mins[i]) {
                    row_mins[i] = matrix[i][j];
                }
            }
        }
    }
    
    // Параллельный поиск максимума среди минимумов
    int max_val = row_mins[0];
    #pragma omp parallel for reduction(max:max_val)
    for (int i = 0; i < N; i++) {
        if (row_mins[i] > max_val) {
            max_val = row_mins[i];
        }
    }
    
    return max_val;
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

    std::string parallelism_type;
    int N;

    input_file >> parallelism_type >> N;
    input_file.close();

    if (N <= 0) {
        std::cerr << "Error: N must be positive" << std::endl;
        return 1;
    }

    if (parallelism_type != "sequential" && 
        parallelism_type != "no_nested" && 
        parallelism_type != "nested" && 
        parallelism_type != "collapse") {
        std::cerr << "Error: parallelism_type must be 'sequential', 'no_nested', 'nested', or 'collapse'" << std::endl;
        return 1;
    }

    // Этап 2: Генерация матрицы
    // Используем фиксированный seed для воспроизводимости
    std::vector<std::vector<int>> matrix(N, std::vector<int>(N));
    srand(42);
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            matrix[i][j] = rand() % 1000; // Числа от 0 до 999
        }
    }

    // Этап 3: Проверка поддержки вложенного параллелизма
    if (parallelism_type == "nested") {
        // Устанавливаем максимальное количество уровней активного параллелизма
        // 2 уровня: внешний (по строкам) + внутренний (по элементам строки)
        omp_set_max_active_levels(2);
        
        // Проверяем, что установлено корректно
        if (omp_get_max_active_levels() < 2) {
            std::cerr << "Warning: Nested parallelism is not supported by this OpenMP implementation" << std::endl;
            std::cerr << "Max active levels: " << omp_get_max_active_levels() << std::endl;
            std::cerr << "Falling back to no_nested mode" << std::endl;
            parallelism_type = "no_nested";
        }
    }

    // Этап 4: Выполнение вычислений с измерением времени
    double result = 0.0;
    double start_time = omp_get_wtime();

    if (parallelism_type == "sequential") {
        result = find_max_of_row_mins_sequential(matrix, N);
    } else if (parallelism_type == "no_nested") {
        result = find_max_of_row_mins_no_nested(matrix, N);
    } else if (parallelism_type == "nested") {
        result = find_max_of_row_mins_nested(matrix, N);
    } else if (parallelism_type == "collapse") {
        result = find_max_of_row_mins_collapse(matrix, N);
    }

    double end_time = omp_get_wtime();
    double elapsed_time_sec = end_time - start_time;

    // Этап 5: Вывод результата в формате "result time"
    std::cout << std::fixed
              << std::setprecision(std::numeric_limits<double>::max_digits10)
              << result << " " << elapsed_time_sec
              << std::endl;

    return 0;
}
