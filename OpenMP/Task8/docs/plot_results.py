import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns
import argparse
import sys
from pathlib import Path
import re

def extract_params_from_filename(filename: str) -> tuple:
    """
    Извлекает параметры из имени файла.
    Например: 'vectors_1000_x10.txt' -> ('1000', '10')
              'vectors_100000_x50.txt' -> ('100000', '50')
    """
    match = re.search(r'vectors_(\d+)_x(\d+)', filename)
    if match:
        return match.group(1), match.group(2)
    return 'unknown', 'unknown'

def create_and_save_plots(csv_path: str, output_dir: str):
    """
    Основная функция, которая читает CSV, группирует данные
    и создает графики.
    """
    # --- 1. Чтение и подготовка данных ---
    try:
        df = pd.read_csv(csv_path)
    except FileNotFoundError:
        print(f"Ошибка: Файл не найден по пути '{csv_path}'", file=sys.stderr)
        sys.exit(1)

    required_columns = ['file_name', 'num_threads', 'time_sec', 'binary_name']
    if not all(col in df.columns for col in required_columns):
        print(f"Ошибка: CSV файл должен содержать колонки: {required_columns}", file=sys.stderr)
        sys.exit(1)

    # Добавляем колонки для группировки
    df[['vector_length', 'num_vectors']] = df['file_name'].apply(
        lambda x: pd.Series(extract_params_from_filename(x))
    )

    # --- 2. Агрегация данных ---
    agg_df = df.groupby(['binary_name', 'file_name', 'vector_length', 'num_vectors', 'num_threads'])['time_sec'].agg(
        median_time='median',
        q1_time=lambda x: x.quantile(0.25),
        q3_time=lambda x: x.quantile(0.75)
    ).reset_index()
    
    agg_df['err_lower'] = agg_df['median_time'] - agg_df['q1_time']
    agg_df['err_upper'] = agg_df['q3_time'] - agg_df['median_time']

    # --- 3. Вычисление ускорения (Speedup) ---
    t1_times = agg_df[agg_df['num_threads'] == 1][['binary_name', 'file_name', 'median_time']]
    t1_times = t1_times.rename(columns={'median_time': 't1_median_time'})
    
    agg_df = pd.merge(agg_df, t1_times, on=['binary_name', 'file_name'], how='left')
    agg_df['speedup'] = agg_df.apply(
        lambda row: row['t1_median_time'] / row['median_time'] if row['median_time'] > 0 else 0,
        axis=1
    )

    # --- 4. Создание графиков ---
    # Группируем по длине вектора
    vector_lengths = sorted(agg_df['vector_length'].unique(), key=lambda x: int(x) if x.isdigit() else 0)
    
    for vec_len in vector_lengths:
        vec_len_df = agg_df[agg_df['vector_length'] == vec_len]
        binary_name = vec_len_df['binary_name'].iloc[0]
        
        # Создаем график для этой длины вектора
        fig, axes = plt.subplots(2, 1, figsize=(14, 12))
        sns.set_theme(style="whitegrid")
        
        fig.suptitle(f'Производительность sections для векторов длины {vec_len}\n{binary_name}', 
                     fontsize=16, fontweight='bold')

        plot_runtime_comparison(axes[0], vec_len_df)
        plot_speedup_comparison(axes[1], vec_len_df)

        plt.tight_layout(rect=[0, 0.03, 1, 0.96])

        output_filename = f"{binary_name}_vectors_{vec_len}_comparison.png"
        output_path = Path(output_dir) / output_filename
        plt.savefig(output_path, dpi=300)
        print(f"График сохранен в: {output_path}")
        plt.close(fig)


def plot_runtime_comparison(ax, df: pd.DataFrame):
    """
    Рисует сравнительный график времени выполнения для разного количества векторов.
    """
    num_vectors_list = sorted(df['num_vectors'].unique(), key=lambda x: int(x) if x.isdigit() else 0)
    
    # Цветовая палитра
    colors = sns.color_palette("husl", len(num_vectors_list))
    
    for idx, num_vecs in enumerate(num_vectors_list):
        vecs_df = df[df['num_vectors'] == num_vecs]
        
        ax.errorbar(
            x=vecs_df['num_threads'],
            y=vecs_df['median_time'],
            yerr=[vecs_df['err_lower'], vecs_df['err_upper']],
            fmt='-o',
            markersize=7,
            capsize=5,
            label=f'{num_vecs} векторов',
            color=colors[idx],
            linewidth=2
        )
    
    ax.set_title('Зависимость времени выполнения от числа потоков', fontsize=14, fontweight='bold')
    ax.set_xlabel('Количество потоков', fontsize=12)
    ax.set_ylabel('Медианное время (секунды)', fontsize=12)
    
    unique_threads = sorted(df['num_threads'].unique())
    ax.set_xticks(unique_threads)
    ax.grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.7)
    ax.legend(loc='best', fontsize=10, framealpha=0.9)
    
    # Логарифмическая шкала если нужно
    if df['q3_time'].max() / df['q1_time'].min() > 50:
        ax.set_yscale('log')


def plot_speedup_comparison(ax, df: pd.DataFrame):
    """
    Рисует сравнительный график ускорения для разного количества векторов.
    """
    num_vectors_list = sorted(df['num_vectors'].unique(), key=lambda x: int(x) if x.isdigit() else 0)
    colors = sns.color_palette("husl", len(num_vectors_list))
    
    for idx, num_vecs in enumerate(num_vectors_list):
        vecs_df = df[df['num_vectors'] == num_vecs]
        
        ax.plot(
            vecs_df['num_threads'],
            vecs_df['speedup'],
            '-o',
            markersize=7,
            label=f'{num_vecs} векторов',
            color=colors[idx],
            linewidth=2
        )
    
    # Линия точки безубыточности
    ax.axhline(y=1, color='red', linestyle=':', linewidth=1, label='Точка безубыточности', alpha=0.7)
    
    ax.set_title('Зависимость ускорения от числа потоков', fontsize=14, fontweight='bold')
    ax.set_xlabel('Количество потоков', fontsize=12)
    ax.set_ylabel('Ускорение (Speedup = T1 / Tp)', fontsize=12)
    
    unique_threads = sorted(df['num_threads'].unique())
    ax.set_xticks(unique_threads)
    ax.grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.7)
    ax.legend(loc='best', fontsize=10, framealpha=0.9)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        description="Скрипт для построения графиков производительности Task8 (sections)."
    )
    parser.add_argument(
        "csv_path", type=str, help="Путь к входному CSV файлу с результатами тестов."
    )
    parser.add_argument(
        "-o", "--output-dir", type=str, default=".",
        help="Директория для сохранения графиков (по умолчанию: текущая директория)."
    )
    args = parser.parse_args()
    
    Path(args.output_dir).mkdir(parents=True, exist_ok=True)
    
    create_and_save_plots(args.csv_path, args.output_dir)