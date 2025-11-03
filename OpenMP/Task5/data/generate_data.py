import random
import sys
import os

# python generate_data.py random 2000
# python generate_data.py diag 2000
# python generate_data.py lower_triag 2000
# python generate_data.py upper_triag 2000
# python generate_data.py block 100 2000

def generate_random_matrix(N):
    """Генерирует полностью случайную матрицу"""
    for i in range(N):
        for j in range(N):
            yield str(random.randint(-10000, 10000))

def generate_diagonal_matrix(N):
    """Генерирует диагональную матрицу (ненулевые только на диагонали)"""
    for i in range(N):
        for j in range(N):
            if i == j:
                yield str(random.randint(-10000, 10000))
            else:
                yield "0"

def generate_lower_triangular_matrix(N):
    """Генерирует нижнетреугольную матрицу"""
    for i in range(N):
        for j in range(N):
            if j <= i:
                yield str(random.randint(-10000, 10000))
            else:
                yield "0"

def generate_upper_triangular_matrix(N):
    """Генерирует верхнетреугольную матрицу"""
    for i in range(N):
        for j in range(N):
            if j >= i:
                yield str(random.randint(-10000, 10000))
            else:
                yield "0"

def generate_block_matrix(N, block_size):
    """Генерирует блочную матрицу с шахматным расположением блоков.
    Блоки чередуются: один блок - случайные числа, другой - нули."""
    if N % block_size != 0:
        print(f"Warning: N={N} is not divisible by block_size={block_size}. Some blocks may be incomplete.")
    
    for i in range(N):
        for j in range(N):
            # Определяем индексы блока
            block_i = i // block_size
            block_j = j // block_size
            
            # Шахматный порядок: если сумма индексов блока четная - случайные числа, иначе - нули
            if (block_i + block_j) % 2 == 0:
                yield str(random.randint(-10000, 10000))
            else:
                yield "0"

def generate_filename(matrix_type, N, block_size=None):
    """Генерирует имя файла на основе параметров"""
    if matrix_type == "block":
        return f"matrix_{N}_{matrix_type}_{block_size}.txt"
    else:
        return f"matrix_{N}_{matrix_type}.txt"

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(f"Usage:")
        print(f"  python {sys.argv[0]} random <N>")
        print(f"  python {sys.argv[0]} diag <N>")
        print(f"  python {sys.argv[0]} lower_triag <N>")
        print(f"  python {sys.argv[0]} upper_triag <N>")
        print(f"  python {sys.argv[0]} block <block_size> <N>")
        print()
        print("  <N>: side dimension of the matrix (e.g., 2000 for a 2000x2000 matrix)")
        print("  <block_size>: size of blocks for block matrix (e.g., 100 for 100x100 blocks)")
        print()
        print("Matrix types:")
        print("  random      - fully random matrix")
        print("  diag        - diagonal matrix (non-zero only on diagonal)")
        print("  lower_triag - lower triangular matrix")
        print("  upper_triag - upper triangular matrix")
        print("  block       - block matrix with checkerboard pattern")
        print()
        print("Output format:")
        print("  Filename: matrix_<N>_<type>[_<block_size>].txt")
        print("  Line 1: matrix type (e.g., 'random', 'diag', 'lower_triag', 'upper_triag', 'block 100')")
        print("  Line 2: matrix data (all N*N elements in one line)")
        sys.exit(1)

    matrix_type = sys.argv[1].lower()
    
    if matrix_type == "random":
        if len(sys.argv) != 3:
            print(f"Usage: python {sys.argv[0]} random <N>", file=sys.stderr)
            sys.exit(1)
        
        try:
            N = int(sys.argv[2])
            if N <= 0:
                raise ValueError()
        except ValueError:
            print("Error: <N> must be a positive integer.", file=sys.stderr)
            sys.exit(1)
        
        output_file = generate_filename("random", N)
        print(f"Generating a random {N}x{N} matrix into {output_file}...")
        numbers = generate_random_matrix(N)
        type_line = "random"
        
    elif matrix_type == "diag":
        if len(sys.argv) != 3:
            print(f"Usage: python {sys.argv[0]} diag <N>", file=sys.stderr)
            sys.exit(1)
        
        try:
            N = int(sys.argv[2])
            if N <= 0:
                raise ValueError()
        except ValueError:
            print("Error: <N> must be a positive integer.", file=sys.stderr)
            sys.exit(1)
        
        output_file = generate_filename("diag", N)
        print(f"Generating a diagonal {N}x{N} matrix into {output_file}...")
        numbers = generate_diagonal_matrix(N)
        type_line = "diag"
        
    elif matrix_type == "lower_triag":
        if len(sys.argv) != 3:
            print(f"Usage: python {sys.argv[0]} lower_triag <N>", file=sys.stderr)
            sys.exit(1)
        
        try:
            N = int(sys.argv[2])
            if N <= 0:
                raise ValueError()
        except ValueError:
            print("Error: <N> must be a positive integer.", file=sys.stderr)
            sys.exit(1)
        
        output_file = generate_filename("lower_triag", N)
        print(f"Generating a lower triangular {N}x{N} matrix into {output_file}...")
        numbers = generate_lower_triangular_matrix(N)
        type_line = "lower_triag"
        
    elif matrix_type == "upper_triag":
        if len(sys.argv) != 3:
            print(f"Usage: python {sys.argv[0]} upper_triag <N>", file=sys.stderr)
            sys.exit(1)
        
        try:
            N = int(sys.argv[2])
            if N <= 0:
                raise ValueError()
        except ValueError:
            print("Error: <N> must be a positive integer.", file=sys.stderr)
            sys.exit(1)
        
        output_file = generate_filename("upper_triag", N)
        print(f"Generating an upper triangular {N}x{N} matrix into {output_file}...")
        numbers = generate_upper_triangular_matrix(N)
        type_line = "upper_triag"
        
    elif matrix_type == "block":
        if len(sys.argv) != 4:
            print(f"Usage: python {sys.argv[0]} block <block_size> <N>", file=sys.stderr)
            sys.exit(1)
        
        try:
            block_size = int(sys.argv[2])
            if block_size <= 0:
                raise ValueError()
        except ValueError:
            print("Error: <block_size> must be a positive integer.", file=sys.stderr)
            sys.exit(1)
        
        try:
            N = int(sys.argv[3])
            if N <= 0:
                raise ValueError()
        except ValueError:
            print("Error: <N> must be a positive integer.", file=sys.stderr)
            sys.exit(1)
        
        output_file = generate_filename("block", N, block_size)
        print(f"Generating a block diagonal {N}x{N} matrix (block_size={block_size}) into {output_file}...")
        numbers = generate_block_matrix(N, block_size)
        type_line = f"block {block_size}"
        
    else:
        print(f"Error: Unknown matrix type '{matrix_type}'.", file=sys.stderr)
        print("Valid types: random, diag, lower_triag, upper_triag, block", file=sys.stderr)
        sys.exit(1)
    
    # Записываем в файл: первая строка - тип матрицы, вторая строка - данные
    with open(output_file, 'w') as f:
        f.write(type_line + '\n')
        f.write(' '.join(numbers))

    print(f"Generation complete. File saved as: {output_file}")