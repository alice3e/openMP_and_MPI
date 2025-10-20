// OpenMP/Task3/task3_integral.cpp
// export LDFLAGS="-L$(brew --prefix libomp)/lib"
// export CPPFLAGS="-I$(brew --prefix libomp)/include"
// clang++ -std=c++17 -O3 -Wall $CPPFLAGS -Xpreprocessor -fopenmp task3_intergral.cpp -o bin/task3_intergral_clang $LDFLAGS -lomp

// для запуска
// ./bin/task3_intergral_clang ./data/integral_1e3_-10_10.txt

#include <iostream>
#include <string>
#include <fstream>
#include <cmath> // Для sin, log, sqrt, fabs
#include <iomanip>
#include <limits>
#include <omp.h>

// тяжелая функция для интегрирования
double f(double x) {
    return std::sin(x * x) * std::log(std::fabs(x) + 1.0) + std::sqrt(std::fabs(x));
}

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

    double a, b;
    long long N;
    if (!(input_file >> a >> b >> N)) {
        std::cerr << "Error: Failed to parse input parameters from " << filename << std::endl;
        return 1;
    }
    input_file.close();

    if (N <= 0) {
        std::cerr << "Error: Number of steps N must be positive." << std::endl;
        return 1;
    }

    
    double h = (b - a) / N;
    double total_sum = 0.0;

    double start_time = omp_get_wtime();

    #pragma omp parallel for reduction(+:total_sum)
    for (long long i = 0; i < N; ++i) {
        double x_i = a + i * h;
        total_sum += f(x_i);
    }

    double integral_result = h * total_sum;
    double end_time = omp_get_wtime();
    double elapsed_time_sec = end_time - start_time;


    std::cout << std::fixed
              << std::setprecision(std::numeric_limits<double>::max_digits10)
              << integral_result << " " << elapsed_time_sec 
              << std::endl;

    return 0;
}