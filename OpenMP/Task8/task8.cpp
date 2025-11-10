// OpenMP/Task8/task8.cpp
// export LDFLAGS="-L$(brew --prefix libomp)/lib"
// export CPPFLAGS="-I$(brew --prefix libomp)/include"
// clang++ -std=c++17 -O3 -Wall $CPPFLAGS -Xpreprocessor -fopenmp task8.cpp -o bin/task8_clang $LDFLAGS -lomp

// для запуска
// ./bin/task8_clang ./data/vectors_1000_x5.txt

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <iomanip>
#include <omp.h>

void print_usage() {
    std::cerr << "Usage: ./program_name <path_to_input_file>" << std::endl;
    std::cerr << "Input file format:" << std::endl;
    std::cerr << "  Line 1: vector_length num_vectors" << std::endl;
    std::cerr << "  Next num_vectors lines: vector elements" << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        print_usage();
        return 1;
    }
    
    std::string filename = argv[1];
    
    // Переменные для хранения данных (shared между секциями)
    size_t vector_length = 0;
    size_t num_vectors = 0;
    std::vector<std::vector<double>> vectors;
    std::vector<double> dot_products;
    
    double total_time = 0.0;
    double start_time = omp_get_wtime();
    
    // Этап 1: Чтение данных из файла
    std::ifstream input_file(filename);
    if (!input_file.is_open()) {
        std::cerr << "Error: Could not open file " << filename << std::endl;
        return 1;
    }
    
    input_file >> vector_length >> num_vectors;
    
    if (vector_length == 0 || num_vectors == 0) {
        std::cerr << "Error: Invalid vector_length or num_vectors" << std::endl;
        input_file.close();
        return 1;
    }
    
    if (num_vectors < 2) {
        std::cerr << "Error: Need at least 2 vectors for dot product" << std::endl;
        input_file.close();
        return 1;
    }
    
    // Читаем все векторы
    vectors.resize(num_vectors);
    for (size_t i = 0; i < num_vectors; i++) {
        vectors[i].resize(vector_length);
        for (size_t j = 0; j < vector_length; j++) {
            if (!(input_file >> vectors[i][j])) {
                std::cerr << "Error: Failed to read vector data" << std::endl;
                input_file.close();
                return 1;
            }
        }
    }
    
    input_file.close();
    
    // Этап 2: Используем sections для параллельного вычисления разных пар
    // Вычисляем скалярные произведения последовательных пар векторов
    size_t num_products = num_vectors - 1;
    dot_products.resize(num_products);
    
    // Распараллеливаем вычисление скалярных произведений с помощью sections
    #pragma omp parallel sections
    {
        // Каждая секция вычисляет скалярное произведение для своей пары векторов
        #pragma omp section
        {
            // Секция 1: вычисляем первую половину пар
            for (size_t i = 0; i < num_products / 2; i++) {
                double product = 0.0;
                for (size_t j = 0; j < vector_length; j++) {
                    product += vectors[i][j] * vectors[i + 1][j];
                }
                dot_products[i] = product;
            }
        }
        
        #pragma omp section
        {
            // Секция 2: вычисляем вторую половину пар
            for (size_t i = num_products / 2; i < num_products; i++) {
                double product = 0.0;
                for (size_t j = 0; j < vector_length; j++) {
                    product += vectors[i][j] * vectors[i + 1][j];
                }
                dot_products[i] = product;
            }
        }
    }
    
    double end_time = omp_get_wtime();
    total_time = end_time - start_time;
    
    // Вычисляем сумму всех скалярных произведений как результат
    double result = 0.0;
    for (double prod : dot_products) {
        result += prod;
    }
    
    // Вывод результата в формате "result time"
    std::cout << std::fixed
              << std::setprecision(std::numeric_limits<double>::max_digits10)
              << result << " " << total_time
              << std::endl;
    
    return 0;
}
