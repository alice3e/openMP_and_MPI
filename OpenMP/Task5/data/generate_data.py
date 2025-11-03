import random
import sys

# python generate_data.py random 2000 ./matrix_2000_random.txt
# python generate_data.py diag 2000 ./matrix_2000_diag.txt
# python generate_data.py block 100 2000 ./matrix_2000_block_100.txt

def generate_random_matrix(N):
    """Генерирует полностью случайную матрицу"""
    for i in range(N):
        for j in range(N):
            yield str(random.randint(-10000, 10000))

def generate_diagonal_matrix(N):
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

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(f"Usage:")
        print(f"  python {sys.argv[0]} random <N> <output_file>")
        print(f"  python {sys.argv[0]} diag <N> <output_file>")
        print(f"  python {sys.argv[0]} block <block_size> <N> <output_file>")
        print()
        print("  <N>: side dimension of the matrix (e.g., 2000 for a 2000x2000 matrix)")
        print("  <output_file>: path to output file")
        print("  <block_size>: size of blocks for block matrix (e.g., 100 for 100x100 blocks)")
        print()
        print("Matrix types:")
        print("  random - fully random matrix")
        print("  diag   - upper triangular matrix")
        print("  block  - block matrix with checkerboard pattern")
        print()
        print("Output format:")
        print("  Line 1: matrix type (e.g., 'random', 'diag', 'block 100')")
        print("  Line 2: matrix data (all N*N elements in one line)")
        sys.exit(1)

    matrix_type = sys.argv[1].lower()
    
    if matrix_type == "random":
        if len(sys.argv) != 4:
            print(f"Usage: python {sys.argv[0]} random <N> <output_file>", file=sys.stderr)
            sys.exit(1)
        
        try:
            N = int(sys.argv[2])
            if N <= 0:
                raise ValueError()
        except ValueError:
            print("Error: <N> must be a positive integer.", file=sys.stderr)
            sys.exit(1)
        
        output_file = sys.argv[3]
        print(f"Generating a random {N}x{N} matrix into {output_file}...")
        numbers = generate_random_matrix(N)
        type_line = "random"
        
    elif matrix_type == "diag":
        if len(sys.argv) != 4:
            print(f"Usage: python {sys.argv[0]} diag <N> <output_file>", file=sys.stderr)
            sys.exit(1)
        
        try:
            N = int(sys.argv[2])
            if N <= 0:
                raise ValueError()
        except ValueError:
            print("Error: <N> must be a positive integer.", file=sys.stderr)
            sys.exit(1)
        
        output_file = sys.argv[3]
        print(f"Generating an upper triangular {N}x{N} matrix into {output_file}...")
        numbers = generate_diagonal_matrix(N)
        type_line = "diag"
        
    elif matrix_type == "block":
        if len(sys.argv) != 5:
            print(f"Usage: python {sys.argv[0]} block <block_size> <N> <output_file>", file=sys.stderr)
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
        
        output_file = sys.argv[4]
        print(f"Generating a block diagonal {N}x{N} matrix (block_size={block_size}) into {output_file}...")
        numbers = generate_block_matrix(N, block_size)
        type_line = f"block {block_size}"
        
    else:
        print(f"Error: Unknown matrix type '{matrix_type}'.", file=sys.stderr)
        print("Valid types: random, diag, block", file=sys.stderr)
        sys.exit(1)
    
    # Записываем в файл: первая строка - тип матрицы, вторая строка - данные
    with open(output_file, 'w') as f:
        f.write(type_line + '\n')
        f.write(' '.join(numbers))

    print("Generation complete.")