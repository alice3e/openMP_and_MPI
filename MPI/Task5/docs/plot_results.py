import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns
import argparse
import sys
from pathlib import Path
import numpy as np

def create_and_save_plots(csv_path: str, output_dir: str):
    """
    Основная функция для создания графиков анализа баланса вычислений/коммуникаций
    """
    # --- 1. Чтение и подготовка данных ---
    try:
        df = pd.read_csv(csv_path)
    except FileNotFoundError:
        print(f"Ошибка: Файл не найден по пути '{csv_path}'", file=sys.stderr)
        sys.exit(1)

    required_columns = ['pattern', 'compute_us', 'message_size', 'num_processes', 'time_sec']
    if not all(col in df.columns for col in required_columns):
        print(f"Ошибка: CSV файл должен содержать колонки: {required_columns}", file=sys.stderr)
        sys.exit(1)

    # Фильтруем ошибочные записи
    df = df[df['time_sec'] != 'ERROR']
    df['time_sec'] = pd.to_numeric(df['time_sec'])

    # --- 2. Агрегация данных ---
    agg_df = df.groupby(['pattern', 'compute_us', 'message_size', 'num_processes'])['time_sec'].agg(
        median_time='median',
        min_time='min',
        max_time='max'
    ).reset_index()
    
    agg_df['err_min'] = agg_df['median_time'] - agg_df['min_time']
    agg_df['err_max'] = agg_df['max_time'] - agg_df['median_time']

    # --- 3. Вычисление ускорения ---
    # Для каждой комбинации (pattern, compute_us, message_size) берем время на 1 процессе
    t1_times = agg_df[agg_df['num_processes'] == 1][
        ['pattern', 'compute_us', 'message_size', 'median_time']
    ].rename(columns={'median_time': 't1_median_time'})
    
    # Для паттернов, которые не работают с 1 процессом, используем минимальное число процессов
    for pattern in agg_df['pattern'].unique():
        for compute_us in agg_df['compute_us'].unique():
            for message_size in agg_df['message_size'].unique():
                mask = (agg_df['pattern'] == pattern) & \
                       (agg_df['compute_us'] == compute_us) & \
                       (agg_df['message_size'] == message_size)
                
                if mask.sum() > 0:
                    min_procs = agg_df[mask]['num_processes'].min()
                    if min_procs > 1:
                        t1_time = agg_df[mask & (agg_df['num_processes'] == min_procs)]['median_time'].values[0]
                        t1_times = pd.concat([t1_times, pd.DataFrame({
                            'pattern': [pattern],
                            'compute_us': [compute_us],
                            'message_size': [message_size],
                            't1_median_time': [t1_time]
                        })], ignore_index=True)
    
    agg_df = pd.merge(agg_df, t1_times, on=['pattern', 'compute_us', 'message_size'], how='left')
    
    agg_df['speedup'] = agg_df.apply(
        lambda row: row['t1_median_time'] / row['median_time'] if row['median_time'] > 0 else 0,
        axis=1
    )
    
    # Вычисляем эффективность
    agg_df['efficiency'] = agg_df['speedup'] / agg_df['num_processes']

    # --- 4. Создание графиков ---
    create_pattern_comparison_plots(agg_df, output_dir)
    create_compute_balance_plots(agg_df, output_dir)
    create_message_size_plots(agg_df, output_dir)
    create_efficiency_heatmaps(agg_df, output_dir)


def create_pattern_comparison_plots(df: pd.DataFrame, output_dir: str):
    """Сравнение паттернов коммуникации"""
    
    for compute_us in sorted(df['compute_us'].unique()):
        for message_size in sorted(df['message_size'].unique()):
            subset = df[(df['compute_us'] == compute_us) & (df['message_size'] == message_size)]
            
            if subset.empty:
                continue
            
            fig, axes = plt.subplots(2, 1, figsize=(12, 10))
            sns.set_theme(style="whitegrid")
            
            fig.suptitle(
                f'Сравнение паттернов коммуникации\n'
                f'Вычисления: {compute_us}μs, Размер сообщения: {message_size} doubles',
                fontsize=14
            )
            
            # График времени
            ax = axes[0]
            for pattern in subset['pattern'].unique():
                pattern_data = subset[subset['pattern'] == pattern]
                ax.errorbar(
                    pattern_data['num_processes'],
                    pattern_data['median_time'],
                    yerr=[pattern_data['err_min'], pattern_data['err_max']],
                    fmt='-o',
                    markersize=6,
                    capsize=4,
                    label=pattern
                )
            
            ax.set_title('Время выполнения', fontsize=11)
            ax.set_xlabel('Количество процессов')
            ax.set_ylabel('Медианное время (секунды)')
            ax.legend()
            ax.grid(True, alpha=0.3)
            
            # График ускорения
            ax = axes[1]
            for pattern in subset['pattern'].unique():
                pattern_data = subset[subset['pattern'] == pattern]
                ax.plot(
                    pattern_data['num_processes'],
                    pattern_data['speedup'],
                    '-o',
                    markersize=6,
                    label=pattern
                )
            
            # Идеальное ускорение
            processes = sorted(subset['num_processes'].unique())
            ax.plot(processes, processes, '--', color='red', alpha=0.5, label='Идеальное')
            
            ax.set_title('Ускорение', fontsize=11)
            ax.set_xlabel('Количество процессов')
            ax.set_ylabel('Ускорение (Speedup)')
            ax.legend()
            ax.grid(True, alpha=0.3)
            
            plt.tight_layout()
            
            filename = f"pattern_comparison_compute{compute_us}_msg{message_size}.png"
            plt.savefig(Path(output_dir) / filename, dpi=300)
            print(f"График сохранен: {filename}")
            plt.close()


def create_compute_balance_plots(df: pd.DataFrame, output_dir: str):
    """Анализ влияния баланса вычислений/коммуникаций"""
    
    for pattern in df['pattern'].unique():
        for message_size in sorted(df['message_size'].unique()):
            subset = df[(df['pattern'] == pattern) & (df['message_size'] == message_size)]
            
            if subset.empty:
                continue
            
            fig, axes = plt.subplots(2, 1, figsize=(12, 10))
            sns.set_theme(style="whitegrid")
            
            fig.suptitle(
                f'Влияние баланса вычислений/коммуникаций\n'
                f'Паттерн: {pattern}, Размер сообщения: {message_size} doubles',
                fontsize=14
            )
            
            # График времени для разных compute_us
            ax = axes[0]
            for compute_us in sorted(subset['compute_us'].unique()):
                compute_data = subset[subset['compute_us'] == compute_us]
                ax.plot(
                    compute_data['num_processes'],
                    compute_data['median_time'],
                    '-o',
                    markersize=6,
                    label=f'{compute_us}μs'
                )
            
            ax.set_title('Время выполнения при разной вычислительной нагрузке', fontsize=11)
            ax.set_xlabel('Количество процессов')
            ax.set_ylabel('Медианное время (секунды)')
            ax.legend(title='Вычисления')
            ax.grid(True, alpha=0.3)
            
            # График эффективности
            ax = axes[1]
            for compute_us in sorted(subset['compute_us'].unique()):
                compute_data = subset[subset['compute_us'] == compute_us]
                ax.plot(
                    compute_data['num_processes'],
                    compute_data['efficiency'] * 100,
                    '-o',
                    markersize=6,
                    label=f'{compute_us}μs'
                )
            
            ax.axhline(y=100, color='red', linestyle='--', alpha=0.5, label='100% эффективность')
            ax.set_title('Эффективность параллелизации', fontsize=11)
            ax.set_xlabel('Количество процессов')
            ax.set_ylabel('Эффективность (%)')
            ax.legend(title='Вычисления')
            ax.grid(True, alpha=0.3)
            
            plt.tight_layout()
            
            filename = f"compute_balance_{pattern}_msg{message_size}.png"
            plt.savefig(Path(output_dir) / filename, dpi=300)
            print(f"График сохранен: {filename}")
            plt.close()


def create_message_size_plots(df: pd.DataFrame, output_dir: str):
    """Анализ влияния размера сообщений"""
    
    for pattern in df['pattern'].unique():
        for compute_us in sorted(df['compute_us'].unique()):
            subset = df[(df['pattern'] == pattern) & (df['compute_us'] == compute_us)]
            
            if subset.empty:
                continue
            
            fig, ax = plt.subplots(figsize=(12, 6))
            sns.set_theme(style="whitegrid")
            
            for message_size in sorted(subset['message_size'].unique()):
                msg_data = subset[subset['message_size'] == message_size]
                ax.plot(
                    msg_data['num_processes'],
                    msg_data['median_time'],
                    '-o',
                    markersize=6,
                    label=f'{message_size} doubles ({message_size*8//1024}KB)'
                )
            
            ax.set_title(
                f'Влияние размера сообщений\n'
                f'Паттерн: {pattern}, Вычисления: {compute_us}μs',
                fontsize=14
            )
            ax.set_xlabel('Количество процессов')
            ax.set_ylabel('Медианное время (секунды)')
            ax.legend(title='Размер сообщения')
            ax.grid(True, alpha=0.3)
            
            plt.tight_layout()
            
            filename = f"message_size_{pattern}_compute{compute_us}.png"
            plt.savefig(Path(output_dir) / filename, dpi=300)
            print(f"График сохранен: {filename}")
            plt.close()


def create_efficiency_heatmaps(df: pd.DataFrame, output_dir: str):
    """Тепловые карты эффективности"""
    
    for pattern in df['pattern'].unique():
        for message_size in sorted(df['message_size'].unique()):
            subset = df[(df['pattern'] == pattern) & (df['message_size'] == message_size)]
            
            if subset.empty:
                continue
            
            # Создаем pivot table для heatmap
            pivot = subset.pivot_table(
                values='efficiency',
                index='compute_us',
                columns='num_processes',
                aggfunc='mean'
            )
            
            fig, ax = plt.subplots(figsize=(12, 6))
            sns.heatmap(
                pivot * 100,
                annot=True,
                fmt='.1f',
                cmap='RdYlGn',
                center=50,
                vmin=0,
                vmax=100,
                cbar_kws={'label': 'Эффективность (%)'},
                ax=ax
            )
            
            ax.set_title(
                f'Тепловая карта эффективности\n'
                f'Паттерн: {pattern}, Размер сообщения: {message_size} doubles',
                fontsize=14
            )
            ax.set_xlabel('Количество процессов')
            ax.set_ylabel('Время вычислений (μs)')
            
            plt.tight_layout()
            
            filename = f"efficiency_heatmap_{pattern}_msg{message_size}.png"
            plt.savefig(Path(output_dir) / filename, dpi=300)
            print(f"График сохранен: {filename}")
            plt.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        description="Скрипт для построения графиков анализа баланса вычислений/коммуникаций."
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