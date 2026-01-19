#!/usr/bin/env python3
"""
Скрипт для построения графиков результатов Task 9 (Коммуникаторы решетки)

Создает графики сравнения времени выполнения коллективных операций на:
- MPI_COMM_WORLD (все процессы)
- Row communicators (процессы в одной строке)
- Column communicators (процессы в одном столбце)
"""

import pandas as pd
import matplotlib.pyplot as plt
import argparse
import sys
from pathlib import Path
import numpy as np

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
    df = df[df['world_time'] != 'ERROR']
    df = df[df['row_time'] != 'ERROR']
    df = df[df['col_time'] != 'FAILED_EXECUTION']
    df = df[df['col_time'] != 'INVALID_OUTPUT']
    
    # Фильтруем строки с отладочными сообщениями (содержат "Grid" в world_time)
    df = df[df['world_time'] != 'Grid']
    
    # Преобразуем числовые колонки с обработкой ошибок
    try:
        df['world_time'] = pd.to_numeric(df['world_time'], errors='coerce')
        df['row_time'] = pd.to_numeric(df['row_time'], errors='coerce')
        df['col_time'] = pd.to_numeric(df['col_time'], errors='coerce')
        df['data_size'] = pd.to_numeric(df['data_size'], errors='coerce')
        df['num_processes'] = pd.to_numeric(df['num_processes'], errors='coerce')
        df['grid_rows'] = pd.to_numeric(df['grid_rows'], errors='coerce')
        df['grid_cols'] = pd.to_numeric(df['grid_cols'], errors='coerce')
    except Exception as e:
        print(f"Error converting columns to numeric: {e}")
        sys.exit(1)
    
    # Удаляем строки с NaN значениями (результат errors='coerce')
    df = df.dropna()
    
    return df

def calculate_statistics(df):
    """Вычисляет статистику по запускам"""
    # Группируем по всем параметрам кроме run_id
    grouped = df.groupby(['binary_name', 'operation', 'data_size', 'num_processes', 
                          'grid_rows', 'grid_cols'])
    
    stats = grouped.agg({
        'world_time': ['mean', 'std', 'min', 'max', 'count'],
        'row_time': ['mean', 'std', 'min', 'max'],
        'col_time': ['mean', 'std', 'min', 'max']
    }).reset_index()
    
    # Упрощаем названия колонок
    stats.columns = ['binary_name', 'operation', 'data_size', 'num_processes',
                     'grid_rows', 'grid_cols',
                     'world_mean', 'world_std', 'world_min', 'world_max', 'count',
                     'row_mean', 'row_std', 'row_min', 'row_max',
                     'col_mean', 'col_std', 'col_min', 'col_max']
    
    return stats

def plot_operation_comparison(stats, operation, data_size, output_dir):
    """
    Строит график сравнения коммуникаторов для заданной операции и размера данных
    """
    # Фильтруем данные
    data = stats[(stats['operation'] == operation) & 
                 (stats['data_size'] == data_size)].copy()
    
    if data.empty:
        print(f"Warning: No data for operation={operation}, data_size={data_size}")
        return
    
    # Сортируем по числу процессов
    data = data.sort_values('num_processes')
    
    # Создаем фигуру с двумя подграфиками
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(16, 6))
    
    # Цвета для разных коммуникаторов
    colors = {
        'world': '#2E86AB',
        'row': '#A23B72',
        'col': '#F18F01'
    }
    
    markers = {
        'world': 'o',
        'row': 's',
        'col': '^'
    }
    
    labels = {
        'world': 'MPI_COMM_WORLD (all processes)',
        'row': 'Row Communicators',
        'col': 'Column Communicators'
    }
    
    # График 1: Абсолютное время
    for comm_type in ['world', 'row', 'col']:
        mean_col = f'{comm_type}_mean'
        std_col = f'{comm_type}_std'
        
        ax1.plot(data['num_processes'], 
                data[mean_col] * 1000,  # Переводим в миллисекунды
                marker=markers[comm_type],
                color=colors[comm_type],
                linewidth=2,
                markersize=8,
                label=labels[comm_type])
        
        # Добавляем error bars
        ax1.fill_between(data['num_processes'],
                        (data[mean_col] - data[std_col]) * 1000,
                        (data[mean_col] + data[std_col]) * 1000,
                        color=colors[comm_type],
                        alpha=0.2)
    
    ax1.set_xlabel('Number of Processes', fontsize=12, fontweight='bold')
    ax1.set_ylabel('Average Time (ms)', fontsize=12, fontweight='bold')
    ax1.set_title(f'Absolute Performance\n{operation.capitalize()} - {data_size:,} doubles', 
                  fontsize=14, fontweight='bold')
    ax1.legend(loc='best', fontsize=10)
    ax1.grid(True, alpha=0.3, linestyle='--')
    ax1.set_xscale('log', base=2)
    
    # Добавляем аннотации с размерами решетки
    for _, row in data.iterrows():
        ax1.annotate(f"{int(row['grid_rows'])}×{int(row['grid_cols'])}", 
                    xy=(row['num_processes'], row['world_mean'] * 1000),
                    xytext=(0, 10), textcoords='offset points',
                    ha='center', fontsize=8, alpha=0.7)
    
    # График 2: Speedup относительно WORLD
    for comm_type in ['row', 'col']:
        mean_col = f'{comm_type}_mean'
        
        # Вычисляем speedup
        speedup = data['world_mean'] / data[mean_col]
        
        ax2.plot(data['num_processes'], speedup,
                marker=markers[comm_type],
                color=colors[comm_type],
                linewidth=2,
                markersize=8,
                label=labels[comm_type])
    
    # Добавляем линию y=1 (baseline)
    ax2.axhline(y=1.0, color='gray', linestyle='--', linewidth=1.5, 
                label='Baseline (WORLD)', alpha=0.7)
    
    ax2.set_xlabel('Number of Processes', fontsize=12, fontweight='bold')
    ax2.set_ylabel('Speedup vs WORLD', fontsize=12, fontweight='bold')
    ax2.set_title(f'Relative Performance\n{operation.capitalize()} - {data_size:,} doubles', 
                  fontsize=14, fontweight='bold')
    ax2.legend(loc='best', fontsize=10)
    ax2.grid(True, alpha=0.3, linestyle='--')
    ax2.set_xscale('log', base=2)
    
    plt.tight_layout()
    
    # Сохраняем график
    binary_name = data['binary_name'].iloc[0]
    output_file = output_dir / f"{binary_name}_{operation}_{data_size}.png"
    plt.savefig(output_file, dpi=300, bbox_inches='tight')
    print(f"Saved: {output_file}")
    plt.close()

def plot_all_operations_comparison(stats, data_size, output_dir):
    """
    Строит сводный график для всех операций при заданном размере данных
    """
    operations = sorted(stats['operation'].unique())
    
    fig, axes = plt.subplots(2, 2, figsize=(18, 14))
    axes = axes.flatten()
    
    colors = {
        'world': '#2E86AB',
        'row': '#A23B72',
        'col': '#F18F01'
    }
    
    markers = {
        'world': 'o',
        'row': 's',
        'col': '^'
    }
    
    labels = {
        'world': 'WORLD',
        'row': 'Row',
        'col': 'Column'
    }
    
    for idx, operation in enumerate(operations):
        if idx >= 4:
            break
            
        ax = axes[idx]
        data = stats[(stats['operation'] == operation) & 
                     (stats['data_size'] == data_size)].sort_values('num_processes')
        
        if data.empty:
            continue
        
        for comm_type in ['world', 'row', 'col']:
            mean_col = f'{comm_type}_mean'
            
            ax.plot(data['num_processes'],
                   data[mean_col] * 1000,
                   marker=markers[comm_type],
                   color=colors[comm_type],
                   linewidth=2,
                   markersize=6,
                   label=labels[comm_type])
        
        ax.set_xlabel('Number of Processes', fontsize=11, fontweight='bold')
        ax.set_ylabel('Average Time (ms)', fontsize=11, fontweight='bold')
        ax.set_title(f'{operation.capitalize()}', fontsize=12, fontweight='bold')
        ax.legend(loc='best', fontsize=9)
        ax.grid(True, alpha=0.3, linestyle='--')
        ax.set_xscale('log', base=2)
        ax.set_yscale('log')
    
    plt.suptitle(f'All Operations Comparison - {data_size:,} doubles', 
                 fontsize=16, fontweight='bold', y=0.995)
    plt.tight_layout()
    
    binary_name = stats['binary_name'].iloc[0]
    output_file = output_dir / f"{binary_name}_all_operations_{data_size}.png"
    plt.savefig(output_file, dpi=300, bbox_inches='tight')
    print(f"Saved: {output_file}")
    plt.close()

def main():
    parser = argparse.ArgumentParser(
        description='Plot MPI Task 9 results (Grid Communicators)',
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
    
    print(f"Operations: {sorted(df['operation'].unique())}")
    print(f"Data sizes: {sorted(df['data_size'].unique())}")
    print(f"Process counts: {sorted(df['num_processes'].unique())}")
    
    print("\nCalculating statistics...")
    stats = calculate_statistics(df)
    
    if stats.empty:
        print("Error: No statistics could be calculated")
        sys.exit(1)
    
    print("\nGenerating plots...")
    
    # Строим графики для каждой комбинации операции и размера данных
    for operation in sorted(stats['operation'].unique()):
        for data_size in sorted(stats['data_size'].unique()):
            plot_operation_comparison(stats, operation, data_size, output_dir)
    
    # Строим сводные графики для каждого размера данных
    for data_size in sorted(stats['data_size'].unique()):
        plot_all_operations_comparison(stats, data_size, output_dir)
    
    print("\nDone! All plots saved to:", output_dir)

if __name__ == '__main__':
    main()