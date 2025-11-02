import random
import sys

if len(sys.argv) != 3:
    print("Usage: python generate_data.py <num_elements> <output_file>")
    sys.exit(1)

num_elements = int(sys.argv[1])
output_file = sys.argv[2]

with open(output_file, 'w') as f:
    numbers = (str(random.uniform(-10000.0, 10000.0)) for _ in range(num_elements))
    f.write(' '.join(numbers))

print(f"Generated {num_elements} elements in {output_file}")