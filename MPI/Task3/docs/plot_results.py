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

    required_columns = ['file_name', 'num_processes', 'time_sec', 'binary_name']
    if not all(col in df.columns for col in required_columns):
        print(f"Ошибка: CSV файл должен содержать колонки: {required_columns}", file=sys.stderr)
        sys.exit(1)

    # --- 2. Агрегация данных ---
    agg_df = df.groupby(['binary_name', 'file_name', 'num_processes'])['time_sec'].agg(
        median_time='median',
        min_time='min',
        max_time='max'
    ).reset_index()
    
    agg_df['err_min'] = agg_df['median_time'] - agg_df['min_time']
    agg_df['err_max'] = agg_df['max_time'] - agg_df['median_time']

    # --- 3. Вычисление ускорения (Speedup) ---
    t1_times = agg_df[agg_df['num_processes'] == 1][['binary_name', 'file_name', 'median_time']]
    t1_times = t1_times.rename(columns={'median_time': 't1_median_time'})
    
    agg_df = pd.merge(agg_df, t1_times, on=['binary_name', 'file_name'], how='left')
    
    # Защита от деления на ноль, если T1 вдруг оказался равен 0
    agg_df['speedup'] = agg_df.apply(
        lambda row: row['t1_median_time'] / row['median_time'] if row['median_time'] > 0 else 0,
        axis=1
    )

    # --- 4. Построение коллажа графиков для каждой задачи ---
    
    # Уникальные комбинации (бинарник, файл)
    tasks = agg_df[['binary_name', 'file_name']].drop_duplicates().to_records(index=False)
    
    for binary_name, file_name in tasks:
        # Выбираем данные для конкретной задачи
        task_df = agg_df[(agg_df['binary_name'] == binary_name) & (agg_df['file_name'] == file_name)]
        
        # Создаем коллаж из двух графиков (2 строки, 1 колонка)
        fig, axes = plt.subplots(2, 1, figsize=(10, 12))
        sns.set_theme(style="whitegrid")
        
        # Общий заголовок для всего файла
        fig.suptitle(f'Анализ производительности для задачи\n{binary_name} | {file_name}', fontsize=16)

        # Построение каждого графика на своем "холсте" (axes)
        plot_runtime_subplot(axes[0], task_df)
        plot_speedup_subplot(axes[1], task_df)

        # Улучшение расположения элементов
        plt.tight_layout(rect=[0, 0.03, 1, 0.96]) # Оставляем место для suptitle

        # Сохранение файла
        output_filename = f"{binary_name}_{file_name.replace('.txt', '')}.png"
        output_path = Path(output_dir) / output_filename
        plt.savefig(output_path, dpi=300)
        print(f"График сохранен в: {output_path}")
        plt.close(fig) # Закрываем фигуру, чтобы освободить память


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
    
    # Горизонтальная линия на y=1 (нет ускорения/замедления)
    ax.axhline(y=1, color='grey', linestyle=':', label='Точка безубыточности')
    
    ax.set_title('Зависимость ускорения от числа процессов', fontsize=12)
    ax.set_xlabel('Количество процессов')
    ax.set_ylabel('Ускорение (Speedup = T1 / Tp)')
    
    unique_processes = sorted(df['num_processes'].unique())
    ax.set_xticks(unique_processes)
    ax.grid(True, which='both', linestyle='--', linewidth=0.5)
    ax.legend()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        description="Скрипт для построения коллажей графиков производительности из CSV файла."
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