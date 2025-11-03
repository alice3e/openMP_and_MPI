// OpenMP/Task5/task5_maxmin_special_matrix.cpp
// export LDFLAGS="-L$(brew --prefix libomp)/lib"
// export CPPFLAGS="-I$(brew --prefix libomp)/include"
// clang++ -std=c++17 -O3 -Wall $CPPFLAGS -Xpreprocessor -fopenmp task5_maxmin_special_matrix.cpp -o bin/task5_maxmin_special_matrix_clang $LDFLAGS -lomp

// для запуска
// ./bin/task5_maxmin_special_matrix_clang ./data/matrix_500_lower_triag.txt

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <algorithm> 
#include <cmath>
#include <limits>
#include <iomanip>
#include <omp.h>

enum class MatrixType {
    RANDOM,
    DIAG,
    BLOCK,
    TRIANGLE_LOWER,
    TRIANGLE_UPPER
};

struct MatrixInfo {
    MatrixType type;
    int block_size;  // Используется только для BLOCK типа
    std::vector<long long> data;
    long long N;  // Размер матрицы (N x N)
};

void print_usage() {
    std::cerr << "Usage: ./program_name <path_to_matrix>" << std::endl;
}

MatrixInfo read_matrix(const std::string& filename) {
    MatrixInfo info;
    info.block_size = 0;
    
    std::ifstream input_file(filename);
    if (!input_file.is_open()) {
        std::cerr << "Error: Could not open file " << filename << std::endl;
        exit(1);
    }

    // Читаем первую строку для определения типа матрицы
    std::string first_line;
    std::getline(input_file, first_line);
    
    std::istringstream iss(first_line);
    std::string type_str;
    iss >> type_str;
    
    if (type_str == "random") {
        info.type = MatrixType::RANDOM;
    } else if (type_str == "diag") {
        info.type = MatrixType::DIAG;
    } else if (type_str == "block") {
        info.type = MatrixType::BLOCK;
        iss >> info.block_size;
    } else if (type_str == "lower_triag") {
        info.type = MatrixType::TRIANGLE_LOWER;
    } else if (type_str == "upper_triag") {
        info.type = MatrixType::TRIANGLE_UPPER;
    } else {
        std::cerr << "Error: Unknown matrix type: " << type_str << std::endl;
        exit(1);
    }

    // Читаем данные матрицы
    long long value;
    while (input_file >> value) {
        info.data.push_back(value);
    }
    input_file.close();

    if (info.data.empty()) {
        std::cerr << "Error: Matrix data is empty." << std::endl;
        exit(1);
    }

    // Вычисляем размерность матрицы N
    info.N = static_cast<long long>(round(sqrt(info.data.size())));
    if (info.N * info.N != static_cast<long long>(info.data.size())) {
        std::cerr << "Error: The number of elements is not a perfect square." << std::endl;
        exit(1);
    }

    return info;
}

// Для случайной матрицы: стандартный алгоритм
long long maxmin_random(const MatrixInfo& A) {
    long long N = A.N;
    long long max_of_mins = std::numeric_limits<long long>::min();
    
    #pragma omp parallel for reduction(max:max_of_mins)
    for (long long i = 0; i < N; ++i) {
        long long current_row_min = std::numeric_limits<long long>::max();
        
        for (long long j = 0; j < N; ++j) {
            long long index = i * N + j;
            if (A.data[index] < current_row_min) {
                current_row_min = A.data[index];
            }
        }
        
        // reduction(max:) автоматически берёт максимум
        max_of_mins = std::max(max_of_mins, current_row_min);
    }
    
    return max_of_mins;
}

// Для диагональной матрицы: НЕ читаем нулевые элементы!
// Мы ЗНАЕМ, что все недиагональные элементы = 0
// Для N=1: min(row) = A[0][0]
// Для N>1: min(row_i) = min(A[i][i], 0) БЕЗ чтения нулей
long long maxmin_diag(const MatrixInfo& A) {
    long long N = A.N;
    long long max_of_mins = std::numeric_limits<long long>::min();
    
    #pragma omp parallel for reduction(max:max_of_mins)
    for (long long i = 0; i < N; ++i) {
        // Читаем ТОЛЬКО диагональный элемент
        long long diag_val = A.data[i * N + i];
        
        // Для N=1 нет недиагональных элементов
        // Для N>1 есть недиагональные нули
        long long row_min;
        if (N == 1) {
            row_min = diag_val;
        } else {
            row_min = std::min(diag_val, 0LL);
        }
        
        max_of_mins = std::max(max_of_mins, row_min);
    }
    
    return max_of_mins;
}

// Для блочной матрицы: НЕ читаем нулевые блоки!
// Мы ЗНАЕМ, что блок [bi][bj] нулевой, если (bi + bj) нечётное
// Читаем ТОЛЬКО ненулевые блоки
long long maxmin_block(const MatrixInfo& A) {
    long long N = A.N;
    int bs = A.block_size;
    long long num_blocks = N / bs;
    long long max_of_mins = std::numeric_limits<long long>::min();
    
    #pragma omp parallel for reduction(max:max_of_mins)
    for (long long i = 0; i < N; ++i) {
        long long current_row_min = std::numeric_limits<long long>::max();
        long long bi = i / bs;  // Индекс блока по строке
        bool has_zero_block = false;
        
        // Проходим по всем блокам в строке
        for (long long bj = 0; bj < num_blocks; ++bj) {
            // Проверяем, ненулевой ли блок [bi][bj]
            if ((bi + bj) % 2 == 0) {
                // Блок ненулевой, читаем ТОЛЬКО этот блок
                for (long long j = bj * bs; j < (bj + 1) * bs; ++j) {
                    long long index = i * N + j;
                    if (A.data[index] < current_row_min) {
                        current_row_min = A.data[index];
                    }
                }
            } else {
                // Блок нулевой - НЕ читаем его, просто знаем что там 0
                has_zero_block = true;
                break;  // Нашли нулевой блок, минимум строки = 0
            }
        }
        
        // Если есть нулевой блок, минимум = 0
        if (has_zero_block) {
            current_row_min = 0;
        }
        
        // reduction(max:) автоматически берёт максимум
        max_of_mins = std::max(max_of_mins, current_row_min);
    }
    
    return max_of_mins;
}

// Для нижнетреугольной матрицы: НЕ читаем нулевые элементы!
// Мы ЗНАЕМ, что A[i][j] = 0 при j > i
// Читаем ТОЛЬКО элементы j <= i
long long maxmin_triangle_lower(const MatrixInfo& A) {
    long long N = A.N;
    long long max_of_mins = std::numeric_limits<long long>::min();
    
    #pragma omp parallel for reduction(max:max_of_mins)
    for (long long i = 0; i < N; ++i) {
        long long current_row_min = std::numeric_limits<long long>::max();
        
        // Читаем ТОЛЬКО ненулевые элементы (j <= i)
        for (long long j = 0; j <= i; ++j) {
            long long index = i * N + j;
            if (A.data[index] < current_row_min) {
                current_row_min = A.data[index];
            }
        }
        
        // Если i < N-1, то справа есть нули (НЕ читаем их!)
        // Просто сравниваем найденный минимум с 0
        if (i < N - 1) {
            current_row_min = std::min(current_row_min, 0LL);
        }
        
        // reduction(max:) автоматически берёт максимум
        max_of_mins = std::max(max_of_mins, current_row_min);
    }
    
    return max_of_mins;
}

// Для верхнетреугольной матрицы: НЕ читаем нулевые элементы!
// Мы ЗНАЕМ, что A[i][j] = 0 при j < i
// Читаем ТОЛЬКО элементы j >= i
long long maxmin_triangle_upper(const MatrixInfo& A) {
    long long N = A.N;
    long long max_of_mins = std::numeric_limits<long long>::min();
    
    #pragma omp parallel for reduction(max:max_of_mins)
    for (long long i = 0; i < N; ++i) {
        long long current_row_min = std::numeric_limits<long long>::max();
        
        // Читаем ТОЛЬКО ненулевые элементы (j >= i)
        for (long long j = i; j < N; ++j) {
            long long index = i * N + j;
            if (A.data[index] < current_row_min) {
                current_row_min = A.data[index];
            }
        }
        
        // Если i > 0, то слева есть нули (НЕ читаем их!)
        // Просто сравниваем найденный минимум с 0
        if (i > 0) {
            current_row_min = std::min(current_row_min, 0LL);
        }
        
        // reduction(max:) автоматически берёт максимум
        max_of_mins = std::max(max_of_mins, current_row_min);
    }
    
    return max_of_mins;
}

int main(int argc, char* argv[]) {
    // --- Этап 1: Чтение данных (не измеряется) ---
    if (argc != 2) {
        print_usage();
        return 1;
    }
    std::string filename = argv[1];

    MatrixInfo A = read_matrix(filename);

    // --- Этап 2: Вычисления (измеряемый блок) ---
    double start_time = omp_get_wtime();
    
    long long result;
    
    // Выбираем оптимальный алгоритм в зависимости от типа матрицы
    switch (A.type) {
        case MatrixType::RANDOM:
            result = maxmin_random(A);
            break;
        case MatrixType::DIAG:
            result = maxmin_diag(A);
            break;
        case MatrixType::BLOCK:
            result = maxmin_block(A);
            break;
        case MatrixType::TRIANGLE_LOWER:
            result = maxmin_triangle_lower(A);
            break;
        case MatrixType::TRIANGLE_UPPER:
            result = maxmin_triangle_upper(A);
            break;
    }
    
    double end_time = omp_get_wtime();
    double elapsed_time_sec = end_time - start_time;

    // --- Этап 3: Вывод результата ---
    std::cout << result << " " << elapsed_time_sec << std::endl;

    return 0;
}