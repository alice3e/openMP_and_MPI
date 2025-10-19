// OpenMP/Task1/task1_with_reduction.cpp

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <limits>
#include <algorithm>
#include <omp.h>

// генерируем help
void print_usage() {
    std::cerr << "Usage: ./program_name <path_to_input_file>" << std::endl;
}

int main(int argc, char* argv[]) {
    // 1. Проверка и парсинг аргументов командной строки
    if (argc != 2) {
        print_usage();
        return 1;
    }

    std::string filename = argv[1];

    // 2. Чтение данных из файла в вектор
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

    // ---------------------------------------------------------------------------

    // 3. Поиск минимального элемента с использованием OpenMP reduction
    
    // Инициализируем переменную для хранения глобального минимума
    // максимально возможным значением для типа double.
    // Это нейтральный элемент для операции min.
    double global_min = std::numeric_limits<double>::max();

    // Директива OpenMP для распараллеливания цикла for.
    // `parallel for` - это сокращение для блока #pragma omp parallel,
    // внутри которого находится #pragma omp for.
    //
    // `reduction(min:global_min)` - ключевая часть. Она инструктирует OpenMP:
    // 1. Создать для каждого потока свою приватную копию переменной `global_min`.
    // 2. Инициализировать каждую приватную копию значением std::numeric_limits<double>::max().
    // 3. Внутри цикла каждый поток работает только со своей приватной копией,
    //    избегая гонки данных (race condition).
    // 4. После завершения цикла все приватные значения собираются,
    //    и над ними выполняется операция `min`.
    // 5. Итоговый результат записывается в оригинальную переменную `global_min`.
    #pragma omp parallel for reduction(min:global_min)
    for (size_t i = 0; i < vec.size(); i++) {
        if (vec[i] < global_min) {
            global_min = vec[i];
        }
    }

    std::cout << global_min << std::endl;
    return 0;
}