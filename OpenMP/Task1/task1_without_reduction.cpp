// OpenMP/Task1/task1_without_reduction.cpp

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <limits>
#include <algorithm>
#include <omp.h>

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

    double global_min = std::numeric_limits<double>::max();

    // Распараллеливаем цикл for.
    // Переменная `global_min` по умолчанию является общей (`shared`) для всех потоков.
    #pragma omp parallel for
    for (size_t i = 0; i < vec.size(); ++i) {
        // Чтобы избежать состояния гонки при доступе к `global_min`,
        // мы заключаем операцию сравнения и записи в критическую секцию.
        // Это означает, что в любой момент времени только ОДИН поток
        // может выполнять этот блок кода. Все остальные ждут в очереди.
        // Это гарантирует корректность, но сильно снижает производительность.
        #pragma omp critical
        {
            if (vec[i] < global_min) {
                global_min = vec[i];
            }
        }
    }

    std::cout.precision(std::numeric_limits<double>::max_digits10);
    std::cout << global_min << std::endl;

    return 0;
}