// OpenMP/Task2/task2_inner_product.cpp
// export LDFLAGS="-L$(brew --prefix libomp)/lib"
// export CPPFLAGS="-I$(brew --prefix libomp)/include"
// clang++ -std=c++17 -O3 -Wall $CPPFLAGS -Xpreprocessor -fopenmp task2_inner_product.cpp -o bin/task2_inner_product_clang $LDFLAGS -lomp

// для запуска
// ./bin/task2_inner_product_clang ./data/vectors_1e4.txt

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <limits>
#include <omp.h>

void print_usage() {
    std::cerr << "Usage: ./program_name <path_to_input_file>" << std::endl;
}

bool read_vector_from_line(const std::string& line, std::vector<double>& vec) {
    std::stringstream ss(line);
    double value;
    while (ss >> value) {
        vec.push_back(value);
    }
    return ss.eof();
}

int main(int argc, char* argv[]) {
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

    std::vector<double> vec1, vec2;
    std::string line1, line2;

    if (!std::getline(input_file, line1) || !read_vector_from_line(line1, vec1)) {
        std::cerr << "Error: Failed to read or parse the first vector." << std::endl;
        return 1;
    }

    // ======================================================================
    // ИСПРАВЛЕНИЕ 1: Добавлен недостающий блок для чтения второго вектора
    // ======================================================================
    if (!std::getline(input_file, line2) || !read_vector_from_line(line2, vec2)) {
        std::cerr << "Error: Failed to read or parse the second vector." << std::endl;
        return 1;
    }
    
    input_file.close();

    // ======================================================================
    // ИСПРАВЛЕНИЕ 2: Возвращена критически важная проверка размеров векторов
    // ======================================================================
    if (vec1.empty()) {
        std::cerr << "Error: Vectors cannot be empty." << std::endl;
        return 1;
    }
    if (vec1.size() != vec2.size()) {
        std::cerr << "Error: Vectors must have the same length. "
                  << "vec1 has " << vec1.size() << " elements, "
                  << "vec2 has " << vec2.size() << " elements." << std::endl;
        return 1;
    }


    double result = 0.0;
    
    double start_time = omp_get_wtime();

    #pragma omp parallel for reduction(+:result)
    for (size_t i = 0; i < vec1.size(); ++i) {
        result += vec1[i] * vec2[i];
    }

    double end_time = omp_get_wtime();
    double elapsed_time_sec = end_time - start_time;

    std::cout << std::fixed
              << std::setprecision(std::numeric_limits<double>::max_digits10)
              << result << " " << elapsed_time_sec 
              << std::endl;

    return 0;
}