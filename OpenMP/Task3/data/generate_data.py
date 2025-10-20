import sys

if __name__ == "__main__":
    if len(sys.argv) != 5:
        print(f"Usage: python {sys.argv[0]} <a> <b> <N> <output_file>")
        print("Example: python generate_integral_data.py -10 10 10000000 ./data/integral_1e7.txt")
        sys.exit(1)

    try:
        a = float(sys.argv[1])
        b = float(sys.argv[2])
        N = int(sys.argv[3])
        if N <= 0:
            raise ValueError("N must be a positive integer.")
        if a >= b:
            raise ValueError("Start of interval 'a' must be less than end 'b'.")
    except ValueError as e:
        print(f"Error: Invalid arguments. {e}", file=sys.stderr)
        sys.exit(1)
        
    output_file = sys.argv[4]

    print(f"Generating integral parameters a={a}, b={b}, N={N} into {output_file}...")

    # Записываем параметры в одну строку, разделяя пробелами
    with open(output_file, 'w') as f:
        f.write(f"{a} {b} {N}")

    print("Generation complete.")