import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns
import argparse
import sys

# python plot_results.py results.csv -o task2_inner_product.png
def plot_performance_from_csv(csv_path: str, output_path: str):
    """
    Читает CSV файл с результатами бенчмарков и строит график
    зависимости времени выполнения от количества потоков.
    
    Каждый уникальный 'file_name' будет представлен отдельной линией на графике.
    """
    # --- 1. Чтение и подготовка данных ---
    try:
        df = pd.read_csv(csv_path)
    except FileNotFoundError:
        print(f"Ошибка: Файл не найден по пути '{csv_path}'", file=sys.stderr)
        sys.exit(1)

    # Проверка наличия необходимых колонок
    required_columns = ['file_name', 'num_threads', 'time_sec']
    if not all(col in df.columns for col in required_columns):
        print(f"Ошибка: CSV файл должен содержать колонки: {required_columns}", file=sys.stderr)
        sys.exit(1)
        
    # Сортировка данных для корректного отображения линий на графике
    df = df.sort_values(by=['file_name', 'num_threads'])
    
    # --- 2. Создание графика ---
    
    # Задаем стиль и размер графика для лучшей читаемости
    sns.set_theme(style="whitegrid")
    plt.figure(figsize=(12, 7))

    # Используем seaborn.lineplot для автоматического построения нескольких линий
    # `hue` - параметр, который отвечает за группировку и раскраску линий
    # `style` - добавляет разные стили линий (пунктир и т.д.) для лучшей читаемости в ч/б
    # `marker` - добавляет точки на каждую измеренную координату
    plot = sns.lineplot(
        data=df,
        x='num_threads',
        y='time_sec',
        hue='file_name',
        style='file_name',
        marker='o',
        markersize=8
    )

    # --- 3. Настройка внешнего вида графика ---
    
    # Заголовок (можно извлечь имя бинарника, если оно одно для всех тестов)
    binary_name = df['binary_name'].iloc[0] if 'binary_name' in df.columns else "Performance"
    plt.title(f'Зависимость времени выполнения от числа потоков ({binary_name})', fontsize=16)
    
    plt.xlabel('Количество потоков (num_threads)', fontsize=12)
    plt.ylabel('Время выполнения (секунды)', fontsize=12)
    
    # Устанавливаем метки на оси X, чтобы они точно соответствовали нашим данным
    # Это предотвращает появление "дробных" потоков типа 2.5 на оси
    unique_threads = sorted(df['num_threads'].unique())
    plt.xticks(unique_threads)
    
    plt.legend(title='Размер задачи (file_name)')
    plt.grid(True, which='both', linestyle='--', linewidth=0.5)
    
    # Автоматическое выравнивание элементов
    plt.tight_layout()

    # --- 4. Сохранение и отображение ---
    try:
        plt.savefig(output_path, dpi=300)
        print(f"График успешно сохранен в: {output_path}")
    except Exception as e:
        print(f"Ошибка при сохранении графика: {e}", file=sys.stderr)
        sys.exit(1)

    # Показываем график в интерактивном окне
    plt.show()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        description="Скрипт для построения графиков производительности из CSV файла."
    )
    parser.add_argument(
        "csv_path",
        type=str,
        help="Путь к входному CSV файлу с результатами тестов."
    )
    parser.add_argument(
        "-o", "--output",
        type=str,
        default="performance_graph.png",
        help="Путь для сохранения итогового изображения графика (по умолчанию: performance_graph.png)."
    )
    args = parser.parse_args()
    
    plot_performance_from_csv(args.csv_path, args.output)