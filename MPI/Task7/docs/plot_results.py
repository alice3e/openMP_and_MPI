import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns
import argparse
import sys
from pathlib import Path
import numpy as np

def create_and_save_plots(csv_path: str, output_dir: str):
    """
    Основная функция для создания графиков анализа неблокирующих операций
    """
    # --- 1. Чтение и подготовка данных ---
    try:
        df = pd.read_csv(csv_path)
    except FileNotFoundError:
        print(f"Ошибка: Файл не найден по пути '{csv_path}'", file=sys.stderr)
        sys.exit(1)

    required_columns = ['mode', 'pattern', 'compute_us', 'message_size', 'num_processes', 
                       'total_time', 'comm_time', 'comp_time', 'overlap_efficiency']
    if not all(col in df.columns for col in required_columns):
        print(f"Ошибка: CSV файл должен содержать колонки: {required_columns}", file=sys.stderr)
        sys.exit(1)

    # Фильтруем ошибочные записи
    df = df[df['total_time'] != 'ERROR']
    df['total_time'] = pd.to_numeric(df['total_time'])
    df['comm_time'] = pd.to_numeric(df['comm_time'])
    df['comp_time'] = pd.to_numeric(df['comp_time'])
    df['overlap_efficiency'] = pd.to_numeric(df['overlap_efficiency'])

    # --- 2. Агрегация данных ---
    agg_df = df.groupby(['mode', 'pattern', 'compute_us', 'message_size', 'num_processes']).agg({
        'total_time': ['median', 'min', 'max'],
        'comm_time': 'median',
        'comp_time': 'median',
        'overlap_efficiency': 'median'
    }).reset_index()
    
    # Упрощаем названия колонок
    agg_df.columns = ['mode', 'pattern', 'compute_us', 'message_size', 'num_processes',
                      'total_time_median', 'total_time_min', 'total_time_max',
                      'comm_time_median', 'comp_time_median', 'overlap_efficiency_median']
    
    agg_df['err_min'] = agg_df['total_time_median'] - agg_df['total_time_min']
    agg_df['err_max'] = agg_df['total_time_max'] - agg_df['total_time_median']

    # --- 3. Создание графиков ---
    create_mode_comparison_plots(agg_df, output_dir)
    create_overlap_efficiency_plots(agg_df, output_dir)
    create_compute_balance_plots(agg_df, output_dir)
    create_speedup_plots(agg_df, output_dir)


def create_mode_comparison_plots(df: pd.DataFrame, output_dir: str):
    """Сравнение блокирующего и неблокирующего режимов"""
    
    for pattern in df['pattern'].unique():
        for message_size in sorted(df['message_size'].unique()):
            subset = df[(df['pattern'] == pattern) & (df['message_size'] == message_size)]
            
            if subset.empty:
                continue
            
            fig, axes = plt.subplots(2, 1, figsize=(12, 10))
            sns.set_theme(style="whitegrid")
            
            fig.suptitle(
                f'Сравнение блокирующего и неблокирующего режимов\n'
                f'Паттерн: {pattern}, Размер сообщения: {message_size} doubles',
                fontsize=14
            )
            
            # График времени выполнения
            ax = axes[0]
            for compute_us in sorted(subset['compute_us'].unique()):
                for mode in ['blocking', 'nonblocking']:
                    mode_data = subset[(subset['compute_us'] == compute_us) & (subset['mode'] == mode)]
                    if not mode_data.empty:
                        label = f'{mode} ({compute_us}μs)'
                        linestyle = '-' if mode == 'blocking' else '--'
                        ax.plot(
                            mode_data['num_processes'],
                            mode_data['total_time_median'],
                            linestyle + 'o',
                            markersize=5,
                            label=label
                        )
            
            ax.set_title('Время выполнения', fontsize=11)
            ax.set_xlabel('Количество процессов')
            ax.set_ylabel('Медианное время (секунды)')
            ax.legend(fontsize=8, ncol=2)
            ax.grid(True, alpha=0.3)
            
            # График эффективности совмещения (только для nonblocking)
            ax = axes[1]
            nonblocking_data = subset[subset['mode'] == 'nonblocking']
            for compute_us in sorted(nonblocking_data['compute_us'].unique()):
                compute_data = nonblocking_data[nonblocking_data['compute_us'] == compute_us]
                ax.plot(
                    compute_data['num_processes'],
                    compute_data['overlap_efficiency_median'],
                    '-o',
                    markersize=6,
                    label=f'{compute_us}μs'
                )
            
            ax.set_title('Эффективность совмещения (nonblocking)', fontsize=11)
            ax.set_xlabel('Количество процессов')
            ax.set_ylabel('Эффективность совмещения (%)')
            ax.legend(title='Вычисления')
            ax.grid(True, alpha=0.3)
            
            plt.tight_layout()
            
            filename = f"mode_comparison_{pattern}_msg{message_size}.png"
            plt.savefig(Path(output_dir) / filename, dpi=300)
            print(f"График сохранен: {filename}")
            plt.close()


def create_overlap_efficiency_plots(df: pd.DataFrame, output_dir: str):
    """Анализ эффективности совмещения вычислений и коммуникаций"""
    
    nonblocking_df = df[df['mode'] == 'nonblocking']
    
    for pattern in nonblocking_df['pattern'].unique():
        subset = nonblocking_df[nonblocking_df['pattern'] == pattern]
        
        if subset.empty:
            continue
        
        fig, ax = plt.subplots(figsize=(12, 7))
        sns.set_theme(style="whitegrid")
        
        for message_size in sorted(subset['message_size'].unique()):
            for compute_us in sorted(subset['compute_us'].unique()):
                data = subset[(subset['message_size'] == message_size) & 
                             (subset['compute_us'] == compute_us)]
                if not data.empty and compute_us > 0:  # Пропускаем compute_us=0
                    label = f'{message_size} doubles, {compute_us}μs'
                    ax.plot(
                        data['num_processes'],
                        data['overlap_efficiency_median'],
                        '-o',
                        markersize=5,
                        label=label
                    )
        
        ax.set_title(
            f'Эффективность совмещения вычислений и коммуникаций\n'
            f'Паттерн: {pattern} (неблокирующий режим)',
            fontsize=14
        )
        ax.set_xlabel('Количество процессов', fontsize=12)
        ax.set_ylabel('Эффективность совмещения (%)', fontsize=12)
        ax.legend(fontsize=9, ncol=2)
        ax.grid(True, alpha=0.3)
        
        plt.tight_layout()
        
        filename = f"overlap_efficiency_{pattern}.png"
        plt.savefig(Path(output_dir) / filename, dpi=300)
        print(f"График сохранен: {filename}")
        plt.close()


def create_compute_balance_plots(df: pd.DataFrame, output_dir: str):
    """Анализ баланса вычислений и коммуникаций"""
    
    for pattern in df['pattern'].unique():
        for num_processes in [4, 16, 64]:
            subset = df[(df['pattern'] == pattern) & (df['num_processes'] == num_processes)]
            
            if subset.empty:
                continue
            
            fig, axes = plt.subplots(2, 1, figsize=(12, 10))
            sns.set_theme(style="whitegrid")
            
            fig.suptitle(
                f'Баланс вычислений и коммуникаций\n'
                f'Паттерн: {pattern}, Процессов: {num_processes}',
                fontsize=14
            )
            
            # График времени коммуникаций vs вычислений
            ax = axes[0]
            for mode in ['blocking', 'nonblocking']:
                mode_data = subset[subset['mode'] == mode]
                ax.plot(
                    mode_data['compute_us'],
                    mode_data['comm_time_median'],
                    '-o',
                    markersize=6,
                    label=f'{mode} - comm'
                )
                ax.plot(
                    mode_data['compute_us'],
                    mode_data['comp_time_median'],
                    '--s',
                    markersize=5,
                    label=f'{mode} - comp'
                )
            
            ax.set_title('Время коммуникаций и вычислений', fontsize=11)
            ax.set_xlabel('Время вычислений (μs)')
            ax.set_ylabel('Время (секунды)')
            ax.legend()
            ax.grid(True, alpha=0.3)
            
            # График отношения времени вычислений к коммуникациям
            ax = axes[1]
            for mode in ['blocking', 'nonblocking']:
                mode_data = subset[subset['mode'] == mode].copy()
                mode_data['ratio'] = mode_data['comp_time_median'] / mode_data['comm_time_median']
                ax.plot(
                    mode_data['compute_us'],
                    mode_data['ratio'],
                    '-o',
                    markersize=6,
                    label=mode
                )
            
            ax.axhline(y=1, color='gray', linestyle=':', alpha=0.5, label='Баланс (1:1)')
            ax.set_title('Отношение времени вычислений к коммуникациям', fontsize=11)
            ax.set_xlabel('Время вычислений (μs)')
            ax.set_ylabel('Comp/Comm ratio')
            ax.legend()
            ax.grid(True, alpha=0.3)
            
            plt.tight_layout()
            
            filename = f"compute_balance_{pattern}_np{num_processes}.png"
            plt.savefig(Path(output_dir) / filename, dpi=300)
            print(f"График сохранен: {filename}")
            plt.close()


def create_speedup_plots(df: pd.DataFrame, output_dir: str):
    """Сравнение ускорения блокирующего и неблокирующего режимов"""
    
    for pattern in df['pattern'].unique():
        for compute_us in sorted(df['compute_us'].unique()):
            subset = df[(df['pattern'] == pattern) & (df['compute_us'] == compute_us)]
            
            if subset.empty:
                continue
            
            fig, ax = plt.subplots(figsize=(12, 7))
            sns.set_theme(style="whitegrid")
            
            for mode in ['blocking', 'nonblocking']:
                mode_data = subset[subset['mode'] == mode].sort_values('num_processes')
                if not mode_data.empty:
                    # Вычисляем ускорение относительно минимального числа процессов
                    min_procs = mode_data['num_processes'].min()
                    baseline_time = mode_data[mode_data['num_processes'] == min_procs]['total_time_median'].values[0]
                    speedup = baseline_time / mode_data['total_time_median']
                    
                    ax.plot(
                        mode_data['num_processes'],
                        speedup,
                        '-o',
                        markersize=7,
                        linewidth=2,
                        label=mode.capitalize()
                    )
            
            ax.set_title(
                f'Ускорение: блокирующий vs неблокирующий\n'
                f'Паттерн: {pattern}, Вычисления: {compute_us}μs',
                fontsize=14
            )
            ax.set_xlabel('Количество процессов', fontsize=12)
            ax.set_ylabel('Ускорение (Speedup)', fontsize=12)
            ax.legend(fontsize=11)
            ax.grid(True, alpha=0.3)
            
            plt.tight_layout()
            
            filename = f"speedup_{pattern}_compute{compute_us}.png"
            plt.savefig(Path(output_dir) / filename, dpi=300)
            print(f"График сохранен: {filename}")
            plt.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        description="Скрипт для построения графиков анализа неблокирующих операций MPI."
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