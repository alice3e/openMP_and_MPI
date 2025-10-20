// OpenMP/Task1/task1_without_reduction.cpp
// export LDFLAGS="-L$(brew --prefix libomp)/lib"
// export CPPFLAGS="-I$(brew --prefix libomp)/include"
// clang++ -std=c++17 -O3 -Wall $CPPFLAGS -Xpreprocessor -fopenmp task1_without_reduction.cpp -o bin/task1_without_reduction_clang $LDFLAGS -lomp
// для запуска
// ./bin/task1_without_reduction_clang ./data/vector_1e5.txt

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <limits>
#include <algorithm>
#include <omp.h>
#include <iomanip>

void print_usage() {
    std::cerr << "Usage: ./program_name <path_to_input_file>" << std::endl;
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

    std::vector<double> vec;
    double value;
    while (input_file >> value) {
        vec.push_back(value);
    }
    input_file.close();

    if (vec.empty()) {
        std::cerr << "Error: Input file is empty or contains no valid numbers." << std::endl;
        return 1;
    }

    double result = std::numeric_limits<double>::max();
    double start_time = omp_get_wtime();

    #pragma omp parallel for
    for (size_t i = 0; i < vec.size(); ++i) {
        // только один поток одновременно может выполнять задачу за раз
        #pragma omp critical
        {
            if (vec[i] < result) {
                result = vec[i];
            }
        }
    }

    double end_time = omp_get_wtime();
    double elapsed_time_sec = end_time - start_time;

    std::cout << std::fixed
            << std::setprecision(std::numeric_limits<double>::max_digits10)
            << result << " " << elapsed_time_sec 
            << std::endl;
    
    return 0;
}