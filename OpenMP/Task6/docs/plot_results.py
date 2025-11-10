import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns
import argparse
import sys
from pathlib import Path
import re

def extract_size_from_filename(filename: str) -> str:
    """
    Извлекает размер задачи из имени файла.
    Например: 'for_1000_dynamic.txt' -> '1000'
              'for_5000_static.txt' -> '5000'
    """
    match = re.search(r'for_(\d+)_', filename)
    if match:
        return match.group(1)
    return 'unknown'

def extract_schedule_info(filename: str) -> str:
    """
    Извлекает информацию о schedule из имени файла.
    Например: 'for_1000_dynamic_chunk_10.txt' -> 'dynamic (chunk=10)'
              'for_1000_static.txt' -> 'static'
    """
    # Убираем расширение и префикс
    name = filename.replace('.txt', '')
    
    # Ищем паттерн schedule_chunk_X
    match = re.search(r'_(static|dynamic|guided)(?:_chunk_(\d+))?', name)
    if match:
        schedule = match.group(1)
        chunk = match.group(2)
        if chunk:
            return f"{schedule} (chunk={chunk})"
        return schedule
    return name

def create_and_save_plots(csv_path: str, output_dir: str):
    """
    Основная функция, которая читает CSV, группирует данные по размеру задачи
    и создает графики для каждой группы.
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
    df['size'] = df['file_name'].apply(extract_size_from_filename)
    df['schedule_label'] = df['file_name'].apply(extract_schedule_info)

    # --- 2. Агрегация данных ---
    agg_df = df.groupby(['binary_name', 'file_name', 'size', 'schedule_label', 'num_threads'])['time_sec'].agg(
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

    # --- 4. Группировка по размеру задачи ---
    sizes = sorted(agg_df['size'].unique(), key=lambda x: int(x) if x.isdigit() else 0)
    
    for size in sizes:
        size_df = agg_df[agg_df['size'] == size]
        binary_name = size_df['binary_name'].iloc[0]
        
        # Создаем график для этого размера
        fig, axes = plt.subplots(2, 1, figsize=(14, 12))
        sns.set_theme(style="whitegrid")
        
        fig.suptitle(f'Сравнение режимов распараллеливания для N={size}\n{binary_name}', fontsize=16, fontweight='bold')

        # Передаем данные в функции построения графиков
        plot_runtime_comparison(axes[0], size_df)
        plot_speedup_comparison(axes[1], size_df)

        plt.tight_layout(rect=[0, 0.03, 1, 0.96])

        output_filename = f"{binary_name}_for_{size}_comparison.png"
        output_path = Path(output_dir) / output_filename
        plt.savefig(output_path, dpi=300)
        print(f"График сохранен в: {output_path}")
        plt.close(fig)


def plot_runtime_comparison(ax, df: pd.DataFrame):
    """
    Рисует сравнительный график времени выполнения для разных schedule.
    """
    # Получаем уникальные schedule_label
    schedules = df['schedule_label'].unique()
    
    # Цветовая палитра
    colors = sns.color_palette("husl", len(schedules))
    
    for idx, schedule in enumerate(schedules):
        schedule_df = df[df['schedule_label'] == schedule]
        
        ax.errorbar(
            x=schedule_df['num_threads'],
            y=schedule_df['median_time'],
            yerr=[schedule_df['err_lower'], schedule_df['err_upper']],
            fmt='-o',
            markersize=7,
            capsize=5,
            label=schedule,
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
    Рисует сравнительный график ускорения для разных schedule.
    """
    schedules = df['schedule_label'].unique()
    colors = sns.color_palette("husl", len(schedules))
    
    for idx, schedule in enumerate(schedules):
        schedule_df = df[df['schedule_label'] == schedule]
        
        ax.plot(
            schedule_df['num_threads'],
            schedule_df['speedup'],
            '-o',
            markersize=7,
            label=schedule,
            color=colors[idx],
            linewidth=2
        )
    
    # Линия идеального ускорения
    unique_threads = sorted(df['num_threads'].unique())
    ax.plot(unique_threads, unique_threads, '--', color='gray', linewidth=1.5, 
            label='Идеальное ускорение', alpha=0.7)
    
    ax.axhline(y=1, color='red', linestyle=':', linewidth=1, label='Точка безубыточности', alpha=0.7)
    
    ax.set_title('Зависимость ускорения от числа потоков', fontsize=14, fontweight='bold')
    ax.set_xlabel('Количество потоков', fontsize=12)
    ax.set_ylabel('Ускорение (Speedup = T1 / Tp)', fontsize=12)
    
    ax.set_xticks(unique_threads)
    ax.grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.7)
    ax.legend(loc='best', fontsize=10, framealpha=0.9)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        description="Скрипт для построения сравнительных графиков производительности различных режимов schedule OpenMP."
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