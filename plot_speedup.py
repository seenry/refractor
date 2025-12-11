#!/usr/bin/env python3
import matplotlib.pyplot as plt
import csv
import numpy as np
import argparse

# Parse command line arguments
parser = argparse.ArgumentParser(description='Plot thread scaling speedup comparison')
parser.add_argument('--input', '-i', type=str, default='Untitled spreadsheet - Sheet1.csv',
                    help='Input CSV file (default: Untitled spreadsheet - Sheet1.csv)')
parser.add_argument('--output', '-o', type=str, default='speedup_comparison.png',
                    help='Output plot file (default: speedup_comparison.png)')
parser.add_argument('--ideal', action='store_true',
                    help='Show ideal linear speedup line')
args = parser.parse_args()

# Read data from CSV
threads = []
configs = []
speedups = {}

with open(args.input, 'r') as f:
    reader = csv.reader(f)
    header = next(reader)
    configs = header[1:]  # Skip "Threads" column
    
    for row in reader:
        threads.append(int(row[0]))
        for i, config in enumerate(configs):
            if config not in speedups:
                speedups[config] = []
            speedups[config].append(float(row[i + 1]))

# Create the plot
fig, ax = plt.subplots(figsize=(12, 8))

# Define colors and markers for each configuration
colors = ['#1f77b4', '#ff7f0e', '#2ca02c', '#d62728']
markers = ['o', 's', '^', 'D']
linestyles = ['-', '--', '-.', ':']

# Plot each configuration
for i, config in enumerate(configs):
    ax.plot(threads, speedups[config], 
            label=f'Pop,Dim = {config}',
            color=colors[i % len(colors)],
            marker=markers[i % len(markers)],
            markersize=8,
            linewidth=2.5,
            linestyle=linestyles[i % len(linestyles)],
            alpha=0.8)

# Plot ideal linear speedup if requested
if args.ideal:
    ax.plot(threads, threads, 
            label='Ideal Linear Speedup',
            color='black',
            linestyle=':',
            linewidth=2,
            alpha=0.5)

# Customize the plot
ax.set_xlabel('Number of Threads', fontsize=14, fontweight='bold')
ax.set_ylabel('Speedup', fontsize=14, fontweight='bold')
ax.set_title('Thread Scaling Performance Comparison\n(Population Size, Dimensions)', 
             fontsize=16, fontweight='bold', pad=20)
ax.legend(fontsize=11, loc='best', framealpha=0.9)
ax.grid(True, alpha=0.3, linestyle='--')
ax.set_xscale('log', base=2)
ax.set_yscale('log', base=2)

# Set x-axis ticks to powers of 2
ax.set_xticks(threads)
ax.set_xticklabels([str(t) for t in threads])

# Add efficiency annotations for the last data point of each config
for i, config in enumerate(configs):
    last_threads = threads[-1]
    last_speedup = speedups[config][-1]
    efficiency = (last_speedup / last_threads) * 100
    
    # Annotate on the plot
    ax.annotate(f'{efficiency:.1f}%', 
                xy=(last_threads, last_speedup),
                xytext=(10, 0),
                textcoords='offset points',
                fontsize=9,
                color=colors[i % len(colors)],
                fontweight='bold',
                bbox=dict(boxstyle='round,pad=0.3', 
                         facecolor='white', 
                         edgecolor=colors[i % len(colors)],
                         alpha=0.7))

plt.tight_layout()

# Save the plot
plt.savefig(args.output, dpi=300, bbox_inches='tight')
print(f"Plot saved as '{args.output}'")

# Also show the plot
plt.show()

# Print summary statistics
print("\n" + "="*70)
print("SPEEDUP SUMMARY")
print("="*70)
print(f"\n{'Configuration':<20} {'Threads':<10} {'Speedup':<10} {'Efficiency':<12}")
print("-" * 70)

for config in configs:
    print(f"\n{config:<20}")
    for j, t in enumerate(threads):
        speedup = speedups[config][j]
        efficiency = (speedup / t) * 100
        print(f"{'':<20} {t:<10} {speedup:<10.2f} {efficiency:<12.1f}%")

print("\n" + "="*70)
print("PARALLEL EFFICIENCY AT MAXIMUM THREADS")
print("="*70)
max_threads = threads[-1]
print(f"\nAt {max_threads} threads:")
for config in configs:
    speedup = speedups[config][-1]
    efficiency = (speedup / max_threads) * 100
    print(f"  {config:<20} Speedup: {speedup:>6.2f}x  Efficiency: {efficiency:>6.1f}%")

# Calculate and show scaling factor between 1 and max threads
print("\n" + "="*70)
print("OVERALL SCALING (1 thread → {} threads)".format(max_threads))
print("="*70)
for config in configs:
    initial = speedups[config][0]
    final = speedups[config][-1]
    scaling = final / initial
    print(f"  {config:<20} {scaling:>6.2f}x faster")

print()
