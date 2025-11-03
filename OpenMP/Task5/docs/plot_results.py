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

    required_columns = ['file_name', 'num_threads', 'time_sec', 'binary_name']
    if not all(col in df.columns for col in required_columns):
        print(f"Ошибка: CSV файл должен содержать колонки: {required_columns}", file=sys.stderr)
        sys.exit(1)

    # --- 2. Агрегация данных ---
    # Группируем и вычисляем медиану (для линии), Q1 и Q3 ( для "усов" error bar)
    agg_df = df.groupby(['binary_name', 'file_name', 'num_threads'])['time_sec'].agg(
        median_time='median',
        q1_time=lambda x: x.quantile(0.25),
        q3_time=lambda x: x.quantile(0.75)
    ).reset_index()
    
    # Вычисляем асимметричные погрешности для errorbar:
    # нижний "ус" = медиана - Q1
    # верхний "ус" = Q3 - медиана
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

    # --- 4. Построение коллажа графиков для каждой задачи ---
    tasks = agg_df[['binary_name', 'file_name']].drop_duplicates().to_records(index=False)
    
    for binary_name, file_name in tasks:
        task_df = agg_df[(agg_df['binary_name'] == binary_name) & (agg_df['file_name'] == file_name)]
        
        fig, axes = plt.subplots(2, 1, figsize=(10, 12))
        sns.set_theme(style="whitegrid")
        
        fig.suptitle(f'Анализ производительности для задачи\n{binary_name} | {file_name}', fontsize=16)

        # Передаем агрегированные данные в обе функции
        plot_runtime_subplot_with_iqr(axes[0], task_df)
        plot_speedup_subplot(axes[1], task_df)

        plt.tight_layout(rect=[0, 0.03, 1, 0.96])

        output_filename = f"{binary_name}_{file_name.replace('.txt', '')}.png"
        output_path = Path(output_dir) / output_filename
        plt.savefig(output_path, dpi=300)
        print(f"График сохранен в: {output_path}")
        plt.close(fig)


def plot_runtime_subplot_with_iqr(ax, df: pd.DataFrame):
    """
    Рисует график времени выполнения на переданном холсте (ax).
    Точки - медианные значения. Вертикальные линии показывают
    межквартильный размах (IQR) от Q1 до Q3.
    """
    
    ax.errorbar(
        x=df['num_threads'],
        y=df['median_time'],
        yerr=[df['err_lower'], df['err_upper']], # Используем вычисленные погрешности Q1/Q3
        fmt='-o',
        markersize=7,
        capsize=5,
        color='darkcyan'
    )
    
    ax.set_title('Зависимость времени выполнения от числа потоков (Медиана и IQR)', fontsize=12)
    ax.set_xlabel('Количество потоков')
    ax.set_ylabel('Медианное время (секунды)')
    
    unique_threads = sorted(df['num_threads'].unique())
    ax.set_xticks(unique_threads)
    ax.grid(True, which='both', linestyle='--', linewidth=0.5)
    
    # Используем Q1/Q3 для решения о логарифмической шкале, это более стабильно
    if df['q3_time'].max() / df['q1_time'].min() > 50:
        ax.set_yscale('log')


def plot_speedup_subplot(ax, df: pd.DataFrame):
    """Рисует график ускорения на переданном холсте (ax)."""
    
    ax.plot(
        df['num_threads'],
        df['speedup'],
        '-o',
        markersize=7,
        label='Реальное ускорение (по медиане)',
        color='indigo'
    )
    
    ax.axhline(y=1, color='grey', linestyle=':', label='Точка безубыточности')
    
    ax.set_title('Зависимость ускорения от числа потоков', fontsize=12)
    ax.set_xlabel('Количество потоков')
    ax.set_ylabel('Ускорение (Speedup = T1 / Tp)')
    
    unique_threads = sorted(df['num_threads'].unique())
    ax.set_xticks(unique_threads)
    ax.grid(True, which='both', linestyle='--', linewidth=0.5)
    ax.legend()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        description="Скрипт для построения коллажей графиков производительности из CSV файла."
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