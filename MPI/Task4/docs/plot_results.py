import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns
import argparse
import sys
from pathlib import Path

def create_and_save_plots(csv_path: str, output_dir: str):
    """
    Основная функция, которая читает CSV, подготавливает данные и
    запускает построение графиков для каждой уникальной задачи.
    """
    # --- 1. Чтение и подготовка данных ---
    try:
        df = pd.read_csv(csv_path)
    except FileNotFoundError:
        print(f"Ошибка: Файл не найден по пути '{csv_path}'", file=sys.stderr)
        sys.exit(1)

    required_columns = ['algorithm', 'matrix_size', 'num_processes', 'time_sec', 'binary_name']
    if not all(col in df.columns for col in required_columns):
        print(f"Ошибка: CSV файл должен содержать колонки: {required_columns}", file=sys.stderr)
        sys.exit(1)

    # Фильтруем ошибочные записи
    df = df[df['time_sec'] != 'ERROR']
    df['time_sec'] = pd.to_numeric(df['time_sec'])

    # --- 2. Агрегация данных ---
    agg_df = df.groupby(['binary_name', 'algorithm', 'matrix_size', 'num_processes'])['time_sec'].agg(
        median_time='median',
        min_time='min',
        max_time='max'
    ).reset_index()
    
    agg_df['err_min'] = agg_df['median_time'] - agg_df['min_time']
    agg_df['err_max'] = agg_df['max_time'] - agg_df['median_time']

    # --- 3. Вычисление ускорения (Speedup) ---
    t1_times = agg_df[agg_df['num_processes'] == 1][['binary_name', 'algorithm', 'matrix_size', 'median_time']]
    t1_times = t1_times.rename(columns={'median_time': 't1_median_time'})
    
    agg_df = pd.merge(agg_df, t1_times, on=['binary_name', 'algorithm', 'matrix_size'], how='left')
    
    # Защита от деления на ноль
    agg_df['speedup'] = agg_df.apply(
        lambda row: row['t1_median_time'] / row['median_time'] if row['median_time'] > 0 else 0,
        axis=1
    )

    # --- 4. Построение графиков для каждой комбинации (алгоритм, размер матрицы) ---
    
    # Уникальные комбинации (бинарник, алгоритм, размер матрицы)
    tasks = agg_df[['binary_name', 'algorithm', 'matrix_size']].drop_duplicates().to_records(index=False)
    
    for binary_name, algorithm, matrix_size in tasks:
        # Выбираем данные для конкретной задачи
        task_df = agg_df[
            (agg_df['binary_name'] == binary_name) & 
            (agg_df['algorithm'] == algorithm) & 
            (agg_df['matrix_size'] == matrix_size)
        ]
        
        # Создаем коллаж из двух графиков (2 строки, 1 колонка)
        fig, axes = plt.subplots(2, 1, figsize=(10, 12))
        sns.set_theme(style="whitegrid")
        
        # Общий заголовок для всего файла
        fig.suptitle(
            f'Анализ производительности умножения матриц\n'
            f'{binary_name} | {algorithm} | {matrix_size}x{matrix_size}', 
            fontsize=16
        )

        # Построение каждого графика на своем "холсте" (axes)
        plot_runtime_subplot(axes[0], task_df)
        plot_speedup_subplot(axes[1], task_df)

        # Улучшение расположения элементов
        plt.tight_layout(rect=[0, 0.03, 1, 0.96]) # Оставляем место для suptitle

        # Сохранение файла
        output_filename = f"{binary_name}_{algorithm}_{matrix_size}.png"
        output_path = Path(output_dir) / output_filename
        plt.savefig(output_path, dpi=300)
        print(f"График сохранен в: {output_path}")
        plt.close(fig) # Закрываем фигуру, чтобы освободить память

    # --- 5. Построение сравнительных графиков алгоритмов ---
    create_comparison_plots(agg_df, output_dir)


def plot_runtime_subplot(ax, df: pd.DataFrame):
    """Рисует график времени выполнения на переданном холсте (ax)."""
    
    ax.errorbar(
        x=df['num_processes'],
        y=df['median_time'],
        yerr=[df['err_min'], df['err_max']],
        fmt='-o',
        markersize=7,
        capsize=5,
        color='darkcyan'
    )
    
    ax.set_title('Зависимость времени выполнения от числа процессов', fontsize=12)
    ax.set_xlabel('Количество процессов')
    ax.set_ylabel('Медианное время (секунды)')
    
    unique_processes = sorted(df['num_processes'].unique())
    ax.set_xticks(unique_processes)
    ax.grid(True, which='both', linestyle='--', linewidth=0.5)
    
    # Логарифмическая шкала может быть полезна, если значения сильно разнятся
    if df['median_time'].max() / df['median_time'].min() > 50:
        ax.set_yscale('log')


def plot_speedup_subplot(ax, df: pd.DataFrame):
    """Рисует график ускорения на переданном холсте (ax)."""
    
    ax.plot(
        df['num_processes'],
        df['speedup'],
        '-o',
        markersize=7,
        label='Реальное ускорение',
        color='indigo'
    )
    
    # Идеальное линейное ускорение
    processes = df['num_processes'].values
    ax.plot(
        processes,
        processes,
        '--',
        color='red',
        alpha=0.5,
        label='Идеальное ускорение'
    )
    
    # Горизонтальная линия на y=1 (нет ускорения/замедления)
    ax.axhline(y=1, color='grey', linestyle=':', label='Точка безубыточности')
    
    ax.set_title('Зависимость ускорения от числа процессов', fontsize=12)
    ax.set_xlabel('Количество процессов')
    ax.set_ylabel('Ускорение (Speedup = T1 / Tp)')
    
    unique_processes = sorted(df['num_processes'].unique())
    ax.set_xticks(unique_processes)
    ax.grid(True, which='both', linestyle='--', linewidth=0.5)
    ax.legend()


def create_comparison_plots(df: pd.DataFrame, output_dir: str):
    """Создает графики сравнения алгоритмов для каждого размера матрицы."""
    
    # Уникальные размеры матриц
    matrix_sizes = sorted(df['matrix_size'].unique())
    
    for matrix_size in matrix_sizes:
        size_df = df[df['matrix_size'] == matrix_size]
        
        # Создаем коллаж из двух графиков
        fig, axes = plt.subplots(2, 1, figsize=(12, 12))
        sns.set_theme(style="whitegrid")
        
        fig.suptitle(
            f'Сравнение алгоритмов умножения матриц\n'
            f'Размер матрицы: {matrix_size}x{matrix_size}',
            fontsize=16
        )
        
        # График времени выполнения
        ax = axes[0]
        for algorithm in size_df['algorithm'].unique():
            algo_df = size_df[size_df['algorithm'] == algorithm]
            ax.errorbar(
                x=algo_df['num_processes'],
                y=algo_df['median_time'],
                yerr=[algo_df['err_min'], algo_df['err_max']],
                fmt='-o',
                markersize=7,
                capsize=5,
                label=algorithm
            )
        
        ax.set_title('Время выполнения', fontsize=12)
        ax.set_xlabel('Количество процессов')
        ax.set_ylabel('Медианное время (секунды)')
        ax.legend()
        ax.grid(True, which='both', linestyle='--', linewidth=0.5)
        
        if size_df['median_time'].max() / size_df['median_time'].min() > 50:
            ax.set_yscale('log')
        
        # График ускорения
        ax = axes[1]
        for algorithm in size_df['algorithm'].unique():
            algo_df = size_df[size_df['algorithm'] == algorithm]
            ax.plot(
                algo_df['num_processes'],
                algo_df['speedup'],
                '-o',
                markersize=7,
                label=algorithm
            )
        
        # Идеальное ускорение
        processes = sorted(size_df['num_processes'].unique())
        ax.plot(processes, processes, '--', color='red', alpha=0.5, label='Идеальное')
        
        ax.set_title('Ускорение', fontsize=12)
        ax.set_xlabel('Количество процессов')
        ax.set_ylabel('Ускорение (Speedup)')
        ax.legend()
        ax.grid(True, which='both', linestyle='--', linewidth=0.5)
        
        plt.tight_layout(rect=[0, 0.03, 1, 0.96])
        
        output_filename = f"comparison_matrix_{matrix_size}.png"
        output_path = Path(output_dir) / output_filename
        plt.savefig(output_path, dpi=300)
        print(f"График сравнения сохранен в: {output_path}")
        plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        description="Скрипт для построения графиков производительности умножения матриц из CSV файла."
    )
    parser.add_argument(
        "csv_path",
        type=str,
        help="Путь к входному CSV файлу с результатами тестов."
    )
    parser.add_argument(
        "-o", "--output-dir",
        type=str,
        default=".",
        help="Директория для сохранения графиков (по умолчанию: текущая директория)."
    )
    args = parser.parse_args()
    
    Path(args.output_dir).mkdir(parents=True, exist_ok=True)
    
    create_and_save_plots(args.csv_path, args.output_dir)