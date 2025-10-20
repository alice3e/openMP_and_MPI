import random
import sys

# python generate_vectors.py 10000000 ./vectors_1e7.txt
def generate_vector_string(num_elements: int, min_val: float = -100.0, max_val: float = 100.0) -> str:
    """Генерирует одну строку с num_elements случайными числами."""
    numbers = (str(random.uniform(min_val, max_val)) for _ in range(num_elements))
    return ' '.join(numbers)

if __name__ == "__main__":
    if len(sys.argv) != 3:
        print(f"Usage: python {sys.argv[0]} <num_elements> <output_file>")
        sys.exit(1)

    try:
        num_elements = int(sys.argv[1])
        if num_elements <= 0:
            raise ValueError()
    except ValueError:
        print("Error: <num_elements> must be a positive integer.", file=sys.stderr)
        sys.exit(1)
        
    output_file = sys.argv[2]

    print(f"Generating 2 vectors with {num_elements} elements each into {output_file}...")

    # Генерируем два вектора и записываем их в файл, разделяя символом новой строки
    with open(output_file, 'w') as f:
        # Первый вектор
        vec1_str = generate_vector_string(num_elements)
        f.write(vec1_str)
        
        # Разделитель
        f.write('\n')
        
        # Второй вектор
        vec2_str = generate_vector_string(num_elements)
        f.write(vec2_str)

    print("Generation complete.")