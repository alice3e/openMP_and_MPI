#!/usr/bin/env python3
"""
plot_results.py - Скрипт для визуализации результатов Task 3 (MPI Ping-Pong)

Создает графики для анализа производительности передачи данных между процессами:
1. Bandwidth vs Message Size (same_node vs diff_node)
2. Latency vs Message Size (same_node vs diff_node)
3. RTT Statistics (avg, min, max)

Использование:
    python plot_results.py results.csv -o graphs/
"""

import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns
import argparse
import sys
from pathlib import Path
import numpy as np

def create_and_save_plots(csv_path: str, output_dir: str):
    """
    Основная функция для чтения CSV и создания графиков.
    """
    # --- 1. Чтение данных ---
    try:
        df = pd.read_csv(csv_path)
    except FileNotFoundError:
        print(f"Ошибка: Файл не найден по пути '{csv_path}'", file=sys.stderr)
        sys.exit(1)

    required_columns = ['message_size', 'location', 'bandwidth_bytes_per_sec', 'latency_us', 
                       'avg_rtt', 'min_rtt', 'max_rtt']
    if not all(col in df.columns for col in required_columns):
        print(f"Ошибка: CSV файл должен содержать колонки: {required_columns}", file=sys.stderr)
        sys.exit(1)

    # Фильтруем ошибочные записи
    df = df[df['bandwidth_bytes_per_sec'] != 'ERROR']
    df = df[df['latency_us'] != 'ERROR']
    
    # Преобразуем типы данных
    df['message_size'] = pd.to_numeric(df['message_size'])
    df['bandwidth_bytes_per_sec'] = pd.to_numeric(df['bandwidth_bytes_per_sec'])
    df['latency_us'] = pd.to_numeric(df['latency_us'])
    df['avg_rtt'] = pd.to_numeric(df['avg_rtt'])
    df['min_rtt'] = pd.to_numeric(df['min_rtt'])
    df['max_rtt'] = pd.to_numeric(df['max_rtt'])

    # --- 2. Агрегация данных ---
    agg_df = df.groupby(['message_size', 'location']).agg({
        'bandwidth_bytes_per_sec': ['median', 'min', 'max'],
        'latency_us': ['median', 'min', 'max'],
        'avg_rtt': 'median',
        'min_rtt': 'min',
        'max_rtt': 'max'
    }).reset_index()
    
    # Упрощаем названия колонок
    agg_df.columns = ['message_size', 'location', 
                      'bandwidth_median', 'bandwidth_min', 'bandwidth_max',
                      'latency_median', 'latency_min', 'latency_max',
                      'rtt_avg', 'rtt_min', 'rtt_max']

    # Преобразуем bandwidth в MB/s для удобства
    agg_df['bandwidth_mbps'] = agg_df['bandwidth_median'] / (1024 * 1024)
    agg_df['bandwidth_mbps_min'] = agg_df['bandwidth_min'] / (1024 * 1024)
    agg_df['bandwidth_mbps_max'] = agg_df['bandwidth_max'] / (1024 * 1024)

    # --- 3. Создание графиков ---
    sns.set_theme(style="whitegrid")
    
    # График 1: Bandwidth vs Message Size
    plot_bandwidth(agg_df, output_dir)
    
    # График 2: Latency vs Message Size
    plot_latency(agg_df, output_dir)
    
    # График 3: RTT Statistics
    plot_rtt_statistics(agg_df, output_dir)
    
    # График 4: Сравнительный анализ (коллаж)
    plot_comparison_collage(agg_df, output_dir)

    print(f"\nВсе графики сохранены в директории: {output_dir}")


def plot_bandwidth(df: pd.DataFrame, output_dir: str):
    """График пропускной способности vs размер сообщения."""
    fig, ax = plt.subplots(figsize=(12, 7))
    
    for location in ['same_node', 'diff_node']:
        data = df[df['location'] == location]
        
        ax.plot(
            data['message_size'],
            data['bandwidth_mbps'],
            '-o',
            markersize=8,
            label=f'{location.replace("_", " ").title()}',
            linewidth=2
        )
        
        # Добавляем область неопределенности (min-max)
        ax.fill_between(
            data['message_size'],
            data['bandwidth_mbps_min'],
            data['bandwidth_mbps_max'],
            alpha=0.2
        )
    
    ax.set_xscale('log')
    ax.set_yscale('log')
    ax.set_xlabel('Message Size (bytes)', fontsize=12)
    ax.set_ylabel('Bandwidth (MB/s)', fontsize=12)
    ax.set_title('Bandwidth vs Message Size\n(Same Node vs Different Nodes)', fontsize=14, fontweight='bold')
    ax.legend(fontsize=11)
    ax.grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.7)
    
    plt.tight_layout()
    output_path = Path(output_dir) / 'bandwidth_vs_message_size.png'
    plt.savefig(output_path, dpi=300, bbox_inches='tight')
    print(f"График сохранен: {output_path}")
    plt.close(fig)


def plot_latency(df: pd.DataFrame, output_dir: str):
    """График задержки vs размер сообщения."""
    fig, ax = plt.subplots(figsize=(12, 7))
    
    for location in ['same_node', 'diff_node']:
        data = df[df['location'] == location]
        
        ax.plot(
            data['message_size'],
            data['latency_median'],
            '-o',
            markersize=8,
            label=f'{location.replace("_", " ").title()}',
            linewidth=2
        )
        
        # Добавляем область неопределенности
        ax.fill_between(
            data['message_size'],
            data['latency_min'],
            data['latency_max'],
            alpha=0.2
        )
    
    ax.set_xscale('log')
    ax.set_yscale('log')
    ax.set_xlabel('Message Size (bytes)', fontsize=12)
    ax.set_ylabel('Latency (microseconds)', fontsize=12)
    ax.set_title('One-Way Latency vs Message Size\n(Same Node vs Different Nodes)', fontsize=14, fontweight='bold')
    ax.legend(fontsize=11)
    ax.grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.7)
    
    plt.tight_layout()
    output_path = Path(output_dir) / 'latency_vs_message_size.png'
    plt.savefig(output_path, dpi=300, bbox_inches='tight')
    print(f"График сохранен: {output_path}")
    plt.close(fig)


def plot_rtt_statistics(df: pd.DataFrame, output_dir: str):
    """График статистики RTT (avg, min, max)."""
    fig, axes = plt.subplots(1, 2, figsize=(16, 6))
    
    for idx, location in enumerate(['same_node', 'diff_node']):
        data = df[df['location'] == location]
        ax = axes[idx]
        
        # Преобразуем RTT в микросекунды для удобства
        rtt_avg_us = data['rtt_avg'] * 1e6
        rtt_min_us = data['rtt_min'] * 1e6
        rtt_max_us = data['rtt_max'] * 1e6
        
        ax.plot(data['message_size'], rtt_avg_us, '-o', label='Average RTT', linewidth=2, markersize=7)
        ax.plot(data['message_size'], rtt_min_us, '--s', label='Min RTT', linewidth=1.5, markersize=5, alpha=0.7)
        ax.plot(data['message_size'], rtt_max_us, '--^', label='Max RTT', linewidth=1.5, markersize=5, alpha=0.7)
        
        ax.set_xscale('log')
        ax.set_yscale('log')
        ax.set_xlabel('Message Size (bytes)', fontsize=11)
        ax.set_ylabel('Round-Trip Time (microseconds)', fontsize=11)
        ax.set_title(f'RTT Statistics - {location.replace("_", " ").title()}', fontsize=12, fontweight='bold')
        ax.legend(fontsize=10)
        ax.grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.7)
    
    plt.tight_layout()
    output_path = Path(output_dir) / 'rtt_statistics.png'
    plt.savefig(output_path, dpi=300, bbox_inches='tight')
    print(f"График сохранен: {output_path}")
    plt.close(fig)


def plot_comparison_collage(df: pd.DataFrame, output_dir: str):
    """Коллаж из 4 графиков для сравнительного анализа."""
    fig = plt.figure(figsize=(16, 12))
    gs = fig.add_gridspec(2, 2, hspace=0.3, wspace=0.3)
    
    # График 1: Bandwidth comparison
    ax1 = fig.add_subplot(gs[0, 0])
    for location in ['same_node', 'diff_node']:
        data = df[df['location'] == location]
        ax1.plot(data['message_size'], data['bandwidth_mbps'], '-o', 
                label=location.replace('_', ' ').title(), linewidth=2, markersize=6)
    ax1.set_xscale('log')
    ax1.set_yscale('log')
    ax1.set_xlabel('Message Size (bytes)')
    ax1.set_ylabel('Bandwidth (MB/s)')
    ax1.set_title('Bandwidth Comparison')
    ax1.legend()
    ax1.grid(True, which='both', linestyle='--', alpha=0.5)
    
    # График 2: Latency comparison
    ax2 = fig.add_subplot(gs[0, 1])
    for location in ['same_node', 'diff_node']:
        data = df[df['location'] == location]
        ax2.plot(data['message_size'], data['latency_median'], '-o',
                label=location.replace('_', ' ').title(), linewidth=2, markersize=6)
    ax2.set_xscale('log')
    ax2.set_yscale('log')
    ax2.set_xlabel('Message Size (bytes)')
    ax2.set_ylabel('Latency (μs)')
    ax2.set_title('Latency Comparison')
    ax2.legend()
    ax2.grid(True, which='both', linestyle='--', alpha=0.5)
    
    # График 3: Bandwidth ratio (same_node / diff_node)
    ax3 = fig.add_subplot(gs[1, 0])
    same_data = df[df['location'] == 'same_node'].sort_values('message_size')
    diff_data = df[df['location'] == 'diff_node'].sort_values('message_size')
    ratio = np.array(same_data['bandwidth_mbps'].values) / np.array(diff_data['bandwidth_mbps'].values)
    ax3.plot(same_data['message_size'], ratio, '-o', color='purple', linewidth=2, markersize=7)
    ax3.axhline(y=1, color='red', linestyle='--', label='Equal Performance')
    ax3.set_xscale('log')
    ax3.set_xlabel('Message Size (bytes)')
    ax3.set_ylabel('Bandwidth Ratio (Same/Diff)')
    ax3.set_title('Performance Advantage: Same Node vs Different Nodes')
    ax3.legend()
    ax3.grid(True, which='both', linestyle='--', alpha=0.5)
    
    # График 4: Latency overhead (diff_node - same_node)
    ax4 = fig.add_subplot(gs[1, 1])
    latency_overhead = np.array(diff_data['latency_median'].values) - np.array(same_data['latency_median'].values)
    ax4.plot(same_data['message_size'], latency_overhead, '-o', color='orange', linewidth=2, markersize=7)
    ax4.set_xscale('log')
    ax4.set_xlabel('Message Size (bytes)')
    ax4.set_ylabel('Latency Overhead (μs)')
    ax4.set_title('Additional Latency: Different Nodes vs Same Node')
    ax4.grid(True, which='both', linestyle='--', alpha=0.5)
    
    fig.suptitle('MPI Ping-Pong Performance Analysis\nSame Node vs Different Nodes', 
                 fontsize=16, fontweight='bold', y=0.995)
    
    output_path = Path(output_dir) / 'comparison_collage.png'
    plt.savefig(output_path, dpi=300, bbox_inches='tight')
    print(f"График сохранен: {output_path}")
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        description="Скрипт для построения графиков производительности MPI ping-pong из CSV файла."
    )
    parser.add_argument(
        "csv_path",
        type=str,
        help="Путь к входному CSV файлу с результатами тестов."
    )
    parser.add_argument(
        "-o", "--output-dir",
        type=str,
        default="graphs",
        help="Директория для сохранения графиков (по умолчанию: graphs/)."
    )
    args = parser.parse_args()
    
    Path(args.output_dir).mkdir(parents=True, exist_ok=True)
    
    create_and_save_plots(args.csv_path, args.output_dir)