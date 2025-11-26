#!/usr/bin/env python3
import matplotlib.pyplot as plt
import csv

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
gen_0, best_0, avg_0, worst_0 = read_csv('par.csv')
gen_1, best_1, avg_1, worst_1 = read_csv('seq.csv')

# Create the plot with subplots
fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(12, 10))

# Plot 1: Best fitness comparison
ax1.plot(gen_0, best_0, label='Parallel - Best', marker='o', markersize=3, linewidth=2, alpha=0.7, color='blue')
ax1.plot(gen_1, best_1, label='Sequential- Best', marker='s', markersize=3, linewidth=2, alpha=0.7, color='red')
ax1.set_xlabel('Generation', fontsize=12)
ax1.set_ylabel('Best Fitness', fontsize=12)
ax1.set_title('Best Fitness Evolution Comparison', fontsize=14, fontweight='bold')
ax1.legend(fontsize=10)
ax1.grid(True, alpha=0.3)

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
ax2.set_xlabel('Generation', fontsize=12)
ax2.set_ylabel('Fitness', fontsize=12)
ax2.set_title('Population Fitness Distribution', fontsize=14, fontweight='bold')
ax2.legend(fontsize=10)
ax2.grid(True, alpha=0.3)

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
