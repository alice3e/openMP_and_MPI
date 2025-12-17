import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns
import argparse
import sys
from pathlib import Path

def create_and_save_plots(csv_path: str, output_dir: str):
    """
    Основная функция для создания графиков сравнения режимов передачи данных
    """
    # --- 1. Чтение и подготовка данных ---
    try:
        df = pd.read_csv(csv_path)
    except FileNotFoundError:
        print(f"Ошибка: Файл не найден по пути '{csv_path}'", file=sys.stderr)
        sys.exit(1)

    required_columns = ['mode', 'matrix_size', 'num_processes', 'time_sec']
    if not all(col in df.columns for col in required_columns):
        print(f"Ошибка: CSV файл должен содержать колонки: {required_columns}", file=sys.stderr)
        sys.exit(1)

    # Фильтруем ошибочные записи
    df = df[df['time_sec'] != 'ERROR']
    df['time_sec'] = pd.to_numeric(df['time_sec'])

    # --- 2. Агрегация данных ---
    agg_df = df.groupby(['mode', 'matrix_size', 'num_processes'])['time_sec'].agg(
        median_time='median',
        min_time='min',
        max_time='max'
    ).reset_index()
    
    agg_df['err_min'] = agg_df['median_time'] - agg_df['min_time']
    agg_df['err_max'] = agg_df['max_time'] - agg_df['median_time']

    # --- 3. Вычисление ускорения ---
    # Для каждой комбинации (mode, matrix_size) берем время на 1 процессе
    t1_times = agg_df[agg_df['num_processes'] == 1][
        ['mode', 'matrix_size', 'median_time']
    ].rename(columns={'median_time': 't1_median_time'})
    
    agg_df = pd.merge(agg_df, t1_times, on=['mode', 'matrix_size'], how='left')
    
    agg_df['speedup'] = agg_df.apply(
        lambda row: row['t1_median_time'] / row['median_time'] if row['median_time'] > 0 else 0,
        axis=1
    )
    
    # Вычисляем эффективность
    agg_df['efficiency'] = agg_df['speedup'] / agg_df['num_processes']

    # --- 4. Создание графиков ---
    create_mode_comparison_plots(agg_df, output_dir)
    create_matrix_size_plots(agg_df, output_dir)
    create_efficiency_plots(agg_df, output_dir)


def create_mode_comparison_plots(df: pd.DataFrame, output_dir: str):
    """Сравнение режимов передачи данных для каждого размера матрицы"""
    
    for matrix_size in sorted(df['matrix_size'].unique()):
        subset = df[df['matrix_size'] == matrix_size]
        
        if subset.empty:
            continue
        
        fig, axes = plt.subplots(2, 1, figsize=(12, 10))
        sns.set_theme(style="whitegrid")
        
        fig.suptitle(
            f'Сравнение режимов передачи данных\n'
            f'Размер матрицы: {matrix_size}x{matrix_size}',
            fontsize=14
        )
        
        # График времени
        ax = axes[0]
        for mode in subset['mode'].unique():
            mode_data = subset[subset['mode'] == mode]
            ax.errorbar(
                mode_data['num_processes'],
                mode_data['median_time'],
                yerr=[mode_data['err_min'], mode_data['err_max']],
                fmt='-o',
                markersize=6,
                capsize=4,
                label=mode.capitalize()
            )
        
        ax.set_title('Время выполнения', fontsize=11)
        ax.set_xlabel('Количество процессов')
        ax.set_ylabel('Медианное время (секунды)')
        ax.legend()
        ax.grid(True, alpha=0.3)
        
        # График ускорения
        ax = axes[1]
        for mode in subset['mode'].unique():
            mode_data = subset[subset['mode'] == mode]
            ax.plot(
                mode_data['num_processes'],
                mode_data['speedup'],
                '-o',
                markersize=6,
                label=mode.capitalize()
            )
        
        ax.set_title('Ускорение', fontsize=11)
        ax.set_xlabel('Количество процессов')
        ax.set_ylabel('Ускорение (Speedup)')
        ax.legend()
        ax.grid(True, alpha=0.3)
        
        plt.tight_layout()
        
        filename = f"mode_comparison_matrix{matrix_size}.png"
        plt.savefig(Path(output_dir) / filename, dpi=300)
        print(f"График сохранен: {filename}")
        plt.close()


def create_matrix_size_plots(df: pd.DataFrame, output_dir: str):
    """Анализ влияния размера матрицы для каждого режима"""
    
    for mode in df['mode'].unique():
        subset = df[df['mode'] == mode]
        
        if subset.empty:
            continue
        
        fig, axes = plt.subplots(2, 1, figsize=(12, 10))
        sns.set_theme(style="whitegrid")
        
        fig.suptitle(
            f'Влияние размера матрицы\n'
            f'Режим: {mode.capitalize()}',
            fontsize=14
        )
        
        # График времени для разных размеров
        ax = axes[0]
        for matrix_size in sorted(subset['matrix_size'].unique()):
            size_data = subset[subset['matrix_size'] == matrix_size]
            ax.plot(
                size_data['num_processes'],
                size_data['median_time'],
                '-o',
                markersize=6,
                label=f'{matrix_size}x{matrix_size}'
            )
        
        ax.set_title('Время выполнения при разных размерах матриц', fontsize=11)
        ax.set_xlabel('Количество процессов')
        ax.set_ylabel('Медианное время (секунды)')
        ax.legend(title='Размер матрицы')
        ax.grid(True, alpha=0.3)
        
        # График эффективности
        ax = axes[1]
        for matrix_size in sorted(subset['matrix_size'].unique()):
            size_data = subset[subset['matrix_size'] == matrix_size]
            ax.plot(
                size_data['num_processes'],
                size_data['efficiency'] * 100,
                '-o',
                markersize=6,
                label=f'{matrix_size}x{matrix_size}'
            )
        
        ax.set_title('Эффективность параллелизации', fontsize=11)
        ax.set_xlabel('Количество процессов')
        ax.set_ylabel('Эффективность (%)')
        ax.legend(title='Размер матрицы')
        ax.grid(True, alpha=0.3)
        
        plt.tight_layout()
        
        filename = f"matrix_size_{mode}.png"
        plt.savefig(Path(output_dir) / filename, dpi=300)
        print(f"График сохранен: {filename}")
        plt.close()


def create_efficiency_plots(df: pd.DataFrame, output_dir: str):
    """Сравнительный анализ эффективности режимов"""
    
    for matrix_size in sorted(df['matrix_size'].unique()):
        subset = df[df['matrix_size'] == matrix_size]
        
        if subset.empty:
            continue
        
        fig, ax = plt.subplots(figsize=(12, 6))
        sns.set_theme(style="whitegrid")
        
        for mode in subset['mode'].unique():
            mode_data = subset[subset['mode'] == mode]
            ax.plot(
                mode_data['num_processes'],
                mode_data['efficiency'] * 100,
                '-o',
                markersize=7,
                linewidth=2,
                label=mode.capitalize()
            )
        
        ax.set_title(
            f'Сравнение эффективности режимов передачи данных\n'
            f'Размер матрицы: {matrix_size}x{matrix_size}',
            fontsize=14
        )
        ax.set_xlabel('Количество процессов', fontsize=12)
        ax.set_ylabel('Эффективность (%)', fontsize=12)
        ax.legend(fontsize=11)
        ax.grid(True, alpha=0.3)
        
        plt.tight_layout()
        
        filename = f"efficiency_comparison_matrix{matrix_size}.png"
        plt.savefig(Path(output_dir) / filename, dpi=300)
        print(f"График сохранен: {filename}")
        plt.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        description="Скрипт для построения графиков сравнения режимов передачи данных MPI."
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