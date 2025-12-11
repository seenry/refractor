#!/usr/bin/env python3
import matplotlib.pyplot as plt
import csv
import argparse

# Parse command line arguments
parser = argparse.ArgumentParser(description='Plot genetic algorithm comparison')
parser.add_argument('-x', '--xscale', choices=['linear', 'log'], default='linear',
                    help='X-axis scale: linear or log (default: linear)')
parser.add_argument('-y', '--yscale', choices=['linear', 'log'], default='linear',
                    help='Y-axis scale: linear or log (default: linear)')
parser.add_argument('-xlim', '--xlimit', type=int, default=None,
                    help='Maximum x value to plot (filters data beyond this generation)')
parser.add_argument('-psu', '--parallel-speedup', type=float, default=1.0,
                    help='Parallel speedup factor to scale parallel x-axis by (default: 1.0)')
args = parser.parse_args()

# Read data from CSV files
def read_csv(filename):
    generations = []
    best_fit = []
    avg_fit = []
    worst_fit = []
    with open(filename, 'r') as f:
        for line in f:
            # Skip comment lines
            if line.startswith('#'):
                continue
            # Parse format: (gen, best_fit, avg_fit, worst_fit)
            line = line.strip().strip('()')
            if line:
                parts = line.split(', ')
                generations.append(int(parts[0]))
                best_fit.append(float(parts[1]))
                avg_fit.append(float(parts[2]))
                worst_fit.append(float(parts[3]))
    return generations, best_fit, avg_fit, worst_fit

# Read both datasets
gen_0_orig, best_0, avg_0, worst_0 = read_csv('par.csv')
gen_1_orig, best_1, avg_1, worst_1 = read_csv('seq.csv')

# Keep original generations for comparison
gen_0 = gen_0_orig.copy()
gen_1 = gen_1_orig.copy()

# Create time-adjusted versions
gen_0_time = [g / args.parallel_speedup for g in gen_0_orig] if args.parallel_speedup != 1.0 else gen_0_orig.copy()

# Apply xlimit if specified
if args.xlimit is not None:
    # Filter original generation view
    indices_0 = [i for i, g in enumerate(gen_0) if g <= args.xlimit]
    gen_0 = [gen_0[i] for i in indices_0]
    best_0 = [best_0[i] for i in indices_0]
    avg_0 = [avg_0[i] for i in indices_0]
    worst_0 = [worst_0[i] for i in indices_0]
    
    indices_1 = [i for i, g in enumerate(gen_1) if g <= args.xlimit]
    gen_1 = [gen_1[i] for i in indices_1]
    best_1 = [best_1[i] for i in indices_1]
    avg_1 = [avg_1[i] for i in indices_1]
    worst_1 = [worst_1[i] for i in indices_1]
    
    # Filter time-adjusted view
    time_limit = args.xlimit / args.parallel_speedup if args.parallel_speedup != 1.0 else args.xlimit
    indices_0_time = [i for i, g in enumerate(gen_0_time) if g <= time_limit]
    gen_0_time = [gen_0_time[i] for i in indices_0_time]
    best_0_time = [best_0[i] for i in indices_0_time]
    avg_0_time = [avg_0[i] for i in indices_0_time]
    worst_0_time = [worst_0[i] for i in indices_0_time]
else:
    best_0_time = best_0.copy()
    avg_0_time = avg_0.copy()
    worst_0_time = worst_0.copy()

# Create the plot with subplots (always 2x1)
fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(12, 10))

# Plot 1: Best fitness comparison
ax1.plot(gen_0, best_0, label='Parallel - Best', marker='o', markersize=3, linewidth=2, alpha=0.7, color='blue')
ax1.plot(gen_1, best_1, label='Sequential - Best', marker='s', markersize=3, linewidth=2, alpha=0.7, color='red')

# Add time-adjusted parallel line if speedup is specified
if args.parallel_speedup != 1.0:
    ax1.plot(gen_0_time, best_0_time, label=f'Parallel - Best (time-adjusted {args.parallel_speedup:.2f}x)', 
             marker='o', markersize=2, linewidth=1.5, alpha=0.5, color='blue', linestyle=':')

ax1.set_xlabel('Generation', fontsize=12)
ax1.set_ylabel('Best Fitness', fontsize=12)
ax1.set_title('Best Fitness Evolution Comparison', fontsize=14, fontweight='bold')
ax1.legend(fontsize=10)
ax1.grid(True, alpha=0.3)
if args.xscale == 'log':
    ax1.set_xscale('log')
if args.yscale == 'log':
    ax1.set_yscale('log')

# Add annotations for final best values
final_best_0 = best_0[-1]
final_best_1 = best_1[-1]
ax1.annotate(f'Final: {final_best_0:.2f}', 
             xy=(gen_0[-1], final_best_0), 
             xytext=(10, -20), 
             textcoords='offset points',
             fontsize=9,
             bbox=dict(boxstyle='round,pad=0.3', facecolor='lightblue', alpha=0.7),
             arrowprops=dict(arrowstyle='->', connectionstyle='arc3,rad=0'))
ax1.annotate(f'Final: {final_best_1:.2f}', 
             xy=(gen_1[-1], final_best_1), 
             xytext=(10, 20), 
             textcoords='offset points',
             fontsize=9,
             bbox=dict(boxstyle='round,pad=0.3', facecolor='lightcoral', alpha=0.7),
             arrowprops=dict(arrowstyle='->', connectionstyle='arc3,rad=0'))

# Plot 2: Average and worst fitness comparison
ax2.plot(gen_0, avg_0, label='Parallel - Average', linewidth=2, alpha=0.7, color='blue', linestyle='--')
ax2.plot(gen_0, worst_0, label='Parallel - Worst', linewidth=1.5, alpha=0.5, color='blue', linestyle=':')
ax2.plot(gen_1, avg_1, label='Sequential - Average', linewidth=2, alpha=0.7, color='red', linestyle='--')
ax2.plot(gen_1, worst_1, label='Sequential - Worst', linewidth=1.5, alpha=0.5, color='red', linestyle=':')

# Add time-adjusted parallel lines if speedup is specified
if args.parallel_speedup != 1.0:
    ax2.plot(gen_0_time, avg_0_time, label=f'Parallel - Average (time-adjusted {args.parallel_speedup:.2f}x)', 
             linewidth=1.5, alpha=0.4, color='blue', linestyle=':')
    ax2.plot(gen_0_time, worst_0_time, label=f'Parallel - Worst (time-adjusted {args.parallel_speedup:.2f}x)', 
             linewidth=1, alpha=0.3, color='blue', linestyle=':')

ax2.set_xlabel('Generation', fontsize=12)
ax2.set_ylabel('Fitness', fontsize=12)
ax2.set_title('Population Fitness Distribution', fontsize=14, fontweight='bold')
ax2.legend(fontsize=10)
ax2.grid(True, alpha=0.3)
if args.xscale == 'log':
    ax2.set_xscale('log')
if args.yscale == 'log':
    ax2.set_yscale('log')
    ax1.plot(gen_1, best_1_filt, label='Sequential - Best', marker='s', markersize=3, linewidth=2, alpha=0.7, color='red')
    ax1.set_xlabel('Generation', fontsize=12)
    ax1.set_ylabel('Best Fitness', fontsize=12)
    ax1.set_title('Best Fitness by Generation', fontsize=14, fontweight='bold')
    ax1.legend(fontsize=10)
    ax1.grid(True, alpha=0.3)

plt.tight_layout()


# Save the plot
plt.savefig('ga_comparison.png', dpi=300, bbox_inches='tight')
print("Plot saved as 'ga_comparison.png'")

# Also show the plot
plt.show()

# Print summary statistics
print("\n=== Summary Statistics ===")
print(f"\nParallel:")
print(f"  Initial best:    {best_0[0]:.2f}")
print(f"  Final best:      {best_0[-1]:.2f}")
print(f"  Improvement:     {best_0[-1] - best_0[0]:.2f}")
print(f"  % Improvement:   {100 * (best_0[-1] - best_0[0]) / abs(best_0[0]):.2f}%")
print(f"  Final average:   {avg_0[-1]:.2f}")
print(f"  Final worst:     {worst_0[-1]:.2f}")
print(f"  Final diversity: {worst_0[-1] - best_0[-1]:.2f}")

print(f"\nSequential:")
print(f"  Initial best:    {best_1[0]:.2f}")
print(f"  Final best:      {best_1[-1]:.2f}")
print(f"  Improvement:     {best_1[-1] - best_1[0]:.2f}")
print(f"  % Improvement:   {100 * (best_1[-1] - best_1[0]) / abs(best_1[0]):.2f}%")
print(f"  Final average:   {avg_1[-1]:.2f}")
print(f"  Final worst:     {worst_1[-1]:.2f}")
print(f"  Final diversity: {worst_1[-1] - best_1[-1]:.2f}")

print(f"\nRelative Performance:")
print(f"  Seq. final best is {abs(best_1[-1])/abs(best_0[-1]):.2f}x closer to optimum than par.")
print(f"  Seq. converged {abs(best_1[-1]) / abs(best_0[-1]) * 100:.2f}% better than par.")
