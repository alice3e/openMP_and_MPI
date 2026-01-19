#!/usr/bin/env python3
"""
Скрипт для построения графиков результатов Task 8 (Производные типы данных MPI)

Создает графики сравнения трех методов передачи данных:
- struct: производные типы данных (MPI_Type_create_struct)
- pack: упаковка/распаковка (MPI_Pack/MPI_Unpack)
- separate: отправка отдельных полей

Для каждого размера данных строится график зависимости времени от числа процессов.
"""

import pandas as pd
import matplotlib.pyplot as plt
import argparse
import sys
from pathlib import Path

def load_and_process_data(csv_file):
    """Загружает и обрабатывает данные из CSV файла"""
    try:
        df = pd.read_csv(csv_file)
    except FileNotFoundError:
        print(f"Error: File {csv_file} not found")
        sys.exit(1)
    except pd.errors.EmptyDataError:
        print(f"Error: File {csv_file} is empty")
        sys.exit(1)
    
    # Фильтруем ошибочные записи
    df = df[df['total_time'] != 'ERROR']
    df = df[df['avg_time'] != 'FAILED_EXECUTION']
    df = df[df['avg_time'] != 'INVALID_OUTPUT']
    
    # Преобразуем числовые колонки
    df['total_time'] = pd.to_numeric(df['total_time'])
    df['avg_time'] = pd.to_numeric(df['avg_time'])
    df['num_structs'] = pd.to_numeric(df['num_structs'])
    df['num_processes'] = pd.to_numeric(df['num_processes'])
    
    return df

def calculate_statistics(df):
    """Вычисляет статистику по запускам"""
    # Группируем по всем параметрам кроме run_id
    grouped = df.groupby(['binary_name', 'method', 'num_structs', 'num_processes'])
    
    stats = grouped.agg({
        'avg_time': ['mean', 'std', 'min', 'max', 'count']
    }).reset_index()
    
    # Упрощаем названия колонок
    stats.columns = ['binary_name', 'method', 'num_structs', 'num_processes', 
                     'mean_time', 'std_time', 'min_time', 'max_time', 'count']
    
    return stats

def plot_comparison(stats, num_structs, output_dir):
    """
    Строит график сравнения методов для заданного размера данных
    
    Args:
        stats: DataFrame со статистикой
        num_structs: количество структур для фильтрации
        output_dir: директория для сохранения графиков
    """
    # Фильтруем данные для конкретного размера
    data = stats[stats['num_structs'] == num_structs].copy()
    
    if data.empty:
        print(f"Warning: No data for num_structs={num_structs}")
        return
    
    # Создаем фигуру
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(16, 6))
    
    # Цвета и маркеры для методов
    colors = {
        'struct': '#2E86AB',     # Синий
        'pack': '#A23B72',       # Фиолетовый
        'separate': '#F18F01'    # Оранжевый
    }
    
    markers = {
        'struct': 'o',
        'pack': 's',
        'separate': '^'
    }
    
    labels = {
        'struct': 'Derived Type (MPI_Type_create_struct)',
        'pack': 'Pack/Unpack (MPI_Pack/Unpack)',
        'separate': 'Separate Fields (baseline)'
    }
    
    # График 1: Абсолютное время
    for method in ['struct', 'pack', 'separate']:
        method_data = data[data['method'] == method].sort_values('num_processes')
        
        if not method_data.empty:
            ax1.plot(method_data['num_processes'], 
                    method_data['mean_time'] * 1000,  # Переводим в миллисекунды
                    marker=markers[method],
                    color=colors[method],
                    linewidth=2,
                    markersize=8,
                    label=labels[method])
            
            # Добавляем error bars (стандартное отклонение)
            ax1.fill_between(method_data['num_processes'],
                            (method_data['mean_time'] - method_data['std_time']) * 1000,
                            (method_data['mean_time'] + method_data['std_time']) * 1000,
                            color=colors[method],
                            alpha=0.2)
    
    ax1.set_xlabel('Number of Processes', fontsize=12, fontweight='bold')
    ax1.set_ylabel('Average Time per Iteration (ms)', fontsize=12, fontweight='bold')
    ax1.set_title(f'Absolute Performance\n({num_structs:,} structures)', 
                  fontsize=14, fontweight='bold')
    ax1.legend(loc='best', fontsize=10)
    ax1.grid(True, alpha=0.3, linestyle='--')
    ax1.set_xscale('log', base=2)
    
    # График 2: Относительная производительность (speedup относительно separate)
    baseline_data = data[data['method'] == 'separate'].set_index('num_processes')['mean_time']
    
    for method in ['struct', 'pack']:
        method_data = data[data['method'] == method].sort_values('num_processes')
        
        if not method_data.empty:
            # Вычисляем speedup относительно baseline
            speedup = []
            processes = []
            
            for _, row in method_data.iterrows():
                np = row['num_processes']
                if np in baseline_data.index:
                    speedup.append(baseline_data[np] / row['mean_time'])
                    processes.append(np)
            
            if speedup:
                ax2.plot(processes, speedup,
                        marker=markers[method],
                        color=colors[method],
                        linewidth=2,
                        markersize=8,
                        label=labels[method])
    
    # Добавляем линию y=1 (baseline)
    ax2.axhline(y=1.0, color='gray', linestyle='--', linewidth=1.5, 
                label='Baseline (Separate Fields)', alpha=0.7)
    
    ax2.set_xlabel('Number of Processes', fontsize=12, fontweight='bold')
    ax2.set_ylabel('Speedup vs Baseline', fontsize=12, fontweight='bold')
    ax2.set_title(f'Relative Performance\n({num_structs:,} structures)', 
                  fontsize=14, fontweight='bold')
    ax2.legend(loc='best', fontsize=10)
    ax2.grid(True, alpha=0.3, linestyle='--')
    ax2.set_xscale('log', base=2)
    
    plt.tight_layout()
    
    # Сохраняем график
    binary_name = data['binary_name'].iloc[0]
    output_file = output_dir / f"{binary_name}_{num_structs}_structs.png"
    plt.savefig(output_file, dpi=300, bbox_inches='tight')
    print(f"Saved: {output_file}")
    plt.close()

def plot_scaling_comparison(stats, output_dir):
    """
    Строит график сравнения масштабируемости для всех размеров данных
    """
    fig, axes = plt.subplots(1, 3, figsize=(20, 6))
    
    colors = {
        'struct': '#2E86AB',
        'pack': '#A23B72',
        'separate': '#F18F01'
    }
    
    markers = {
        'struct': 'o',
        'pack': 's',
        'separate': '^'
    }
    
    labels = {
        'struct': 'Derived Type',
        'pack': 'Pack/Unpack',
        'separate': 'Separate Fields'
    }
    
    # Получаем уникальные размеры данных
    num_structs_list = sorted(stats['num_structs'].unique())
    
    for idx, method in enumerate(['struct', 'pack', 'separate']):
        ax = axes[idx]
        
        for num_structs in num_structs_list:
            method_data = stats[(stats['method'] == method) & 
                               (stats['num_structs'] == num_structs)].sort_values('num_processes')
            
            if not method_data.empty:
                ax.plot(method_data['num_processes'],
                       method_data['mean_time'] * 1000,
                       marker=markers[method],
                       color=colors[method],
                       linewidth=2,
                       markersize=6,
                       alpha=0.3 + 0.7 * (num_structs_list.index(num_structs) / len(num_structs_list)),
                       label=f'{num_structs:,} structs')
        
        ax.set_xlabel('Number of Processes', fontsize=12, fontweight='bold')
        ax.set_ylabel('Average Time per Iteration (ms)', fontsize=12, fontweight='bold')
        ax.set_title(f'{labels[method]}', fontsize=14, fontweight='bold')
        ax.legend(loc='best', fontsize=9)
        ax.grid(True, alpha=0.3, linestyle='--')
        ax.set_xscale('log', base=2)
        ax.set_yscale('log')
    
    plt.tight_layout()
    
    binary_name = stats['binary_name'].iloc[0]
    output_file = output_dir / f"{binary_name}_scaling_comparison.png"
    plt.savefig(output_file, dpi=300, bbox_inches='tight')
    print(f"Saved: {output_file}")
    plt.close()

def main():
    parser = argparse.ArgumentParser(
        description='Plot MPI Task 8 results (Derived Datatypes)',
        formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument('csv_file', help='Path to results CSV file')
    parser.add_argument('-o', '--output-dir', default='graphs',
                       help='Output directory for graphs (default: graphs)')
    
    args = parser.parse_args()
    
    # Создаем выходную директорию
    output_dir = Path(args.output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)
    
    print("Loading data...")
    df = load_and_process_data(args.csv_file)
    
    print(f"Loaded {len(df)} valid records")
    
    # Проверяем, есть ли данные
    if df.empty:
        print("Error: No valid data found in CSV file")
        print("Please run tests first to generate data")
        sys.exit(1)
    
    print(f"Methods: {sorted(df['method'].unique())}")
    print(f"Struct counts: {sorted(df['num_structs'].unique())}")
    print(f"Process counts: {sorted(df['num_processes'].unique())}")
    
    print("\nCalculating statistics...")
    stats = calculate_statistics(df)
    
    if stats.empty:
        print("Error: No statistics could be calculated")
        sys.exit(1)
    
    print("\nGenerating plots...")
    
    # Строим графики для каждого размера данных
    for num_structs in sorted(stats['num_structs'].unique()):
        plot_comparison(stats, num_structs, output_dir)
    
    # Строим сводный график масштабируемости только если есть данные
    if len(stats) > 0:
        plot_scaling_comparison(stats, output_dir)
    
    print("\nDone! All plots saved to:", output_dir)

if __name__ == '__main__':
    main()