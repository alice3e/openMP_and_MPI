import random
import sys
# python generate_data.py 2000 ./matrix_2000.txt
if __name__ == "__main__":
    if len(sys.argv) != 3:
        print(f"Usage: python {sys.argv[0]} <N> <output_file>")
        print("  <N>: side dimension of the matrix (e.g., 1000 for a 1000x1000 matrix)")
        sys.exit(1)

    try:
        N = int(sys.argv[1])
        if N <= 0:
            raise ValueError()
    except ValueError:
        print("Error: <N> must be a positive integer.", file=sys.stderr)
        sys.exit(1)
        
    output_file = sys.argv[2]
    num_elements = N * N

    print(f"Generating a {N}x{N} matrix ({num_elements} elements) into {output_file}...")

    # Генерируем N*N случайных целых чисел
    numbers = (str(random.randint(-10000, 10000)) for _ in range(num_elements))
    
    with open(output_file, 'w') as f:
        f.write(' '.join(numbers))

    print("Generation complete.")