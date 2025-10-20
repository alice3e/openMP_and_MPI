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
#include <sstream> // Для std::stringstream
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
    // Парсинг аргументов
    if (argc != 2) {
        print_usage();
        return 1;
    }
    std::string filename = argv[1];

    // читаем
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
    
    input_file.close();

    double scalar_product = 0.0;

    #pragma omp parallel for reduction(+:scalar_product)
    for (size_t i = 0; i < vec1.size(); ++i) {
        scalar_product += vec1[i] * vec2[i];
    }

    std::cout.precision(std::numeric_limits<double>::max_digits10);
    std::cout << scalar_product << std::endl;

    return 0;
}