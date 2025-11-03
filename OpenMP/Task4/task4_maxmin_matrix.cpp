// OpenMP/Task4/task4_maxmin.cpp
// export LDFLAGS="-L$(brew --prefix libomp)/lib"
// export CPPFLAGS="-I$(brew --prefix libomp)/include"
// clang++ -std=c++17 -O3 -Wall $CPPFLAGS -Xpreprocessor -fopenmp task4_maxmin_matrix.cpp -o bin/task4_maxmin_matrix_clang $LDFLAGS -lomp

// для запуска
// ./bin/task4_maxmin_matrix_clang ./data/matrix_1000.txt

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <algorithm> 
#include <cmath>
#include <limits>
#include <iomanip>
#include <omp.h>

void print_usage() {
    std::cerr << "Usage: ./program_name <path_to_input_file>" << std::endl;
}

int main(int argc, char* argv[]) {
    // --- Этап 1: Чтение данных (не измеряется) ---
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

    // Пропускаем первую строку (бесполезный текст)
    std::string first_line;
    std::getline(input_file, first_line);

    std::vector<int> matrix_flat;
    int value;
    while (input_file >> value) {
        matrix_flat.push_back(value);
    }
    input_file.close();

    if (matrix_flat.empty()) {
        std::cerr << "Error: Input file is empty." << std::endl;
        return 1;
    }

    // Вычисляем размерность матрицы N, предполагая, что она квадратная
    long long N = static_cast<long long>(round(sqrt(matrix_flat.size())));
    if (N * N != matrix_flat.size()) {
        std::cerr << "Error: The number of elements is not a perfect square." << std::endl;
        return 1;
    }

    // --- Этап 2: Вычисления (измеряемый блок) ---
    int max_of_mins = std::numeric_limits<int>::min();

    double start_time = omp_get_wtime();

    // Распараллеливаем внешний цикл по строкам (i)
    #pragma omp parallel for reduction(max:max_of_mins)
    for (long long i = 0; i < N; ++i) {
        int current_row_min = std::numeric_limits<int>::max();
        
        for (long long j = 0; j < N; ++j) {
            long long index = i * N + j;
            if (matrix_flat[index] < current_row_min) {
                current_row_min = matrix_flat[index];
            }
        }

        if (current_row_min > max_of_mins) {
            max_of_mins = current_row_min;
        }
    }
   
    double end_time = omp_get_wtime();
    double elapsed_time_sec = end_time - start_time;

    // --- Этап 3: Вывод результата ---
    std::cout << max_of_mins << " " << elapsed_time_sec << std::endl;

    return 0;
}