#!/bin/bash

# Thread scaling analysis script for evo_i_0 benchmark

echo "╔════════════════════════════════════════════════════════════╗"
echo "║     Automated Thread Scaling Analysis for evo_i_0          ║"
echo "╚════════════════════════════════════════════════════════════╝"
echo ""

# Detect available cores
if [[ "$OSTYPE" == "darwin"* ]]; then
    MAX_THREADS=$(sysctl -n hw.ncpu)
else
    MAX_THREADS=$(nproc)
fi

echo "Detected $MAX_THREADS hardware threads"
echo ""

# Thread counts to test
THREAD_COUNTS=(1 2 4 8 16 32 64)

# Filter thread counts based on available hardware
FILTERED_COUNTS=()
for t in "${THREAD_COUNTS[@]}"; do
    if [ $t -le $MAX_THREADS ]; then
        FILTERED_COUNTS+=($t)
    fi
done

# Add max threads if not already in list
if [ ${FILTERED_COUNTS[-1]} -ne $MAX_THREADS ] && [ $MAX_THREADS -gt 1 ]; then
    FILTERED_COUNTS+=($MAX_THREADS)
fi

echo "Testing with thread counts: ${FILTERED_COUNTS[@]}"
echo ""

# Create results directory
mkdir -p scaling_results
TIMESTAMP=$(date +%Y%m%d_%H%M%S)
RESULT_DIR="scaling_results/${TIMESTAMP}"
mkdir -p "$RESULT_DIR"

# CSV header
echo "threads,avg_ms,throughput_M,speedup,efficiency" > "$RESULT_DIR/summary.csv"

# Run benchmarks
BASELINE_TIME=""
for threads in "${FILTERED_COUNTS[@]}"; do
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    echo "Running with $threads thread(s)..."
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    
    # Run benchmark and capture CSV output
    CSV_OUTPUT=$(PARLAY_NUM_THREADS=$threads ./bench --scaling --csv-only 2>&1 | tail -1)
    
    # Also save full output for reference
    FULL_OUTPUT=$(PARLAY_NUM_THREADS=$threads ./bench --scaling 2>&1)
    echo "$FULL_OUTPUT" > "$RESULT_DIR/results_${threads}t.txt"
    
    # Parse CSV: threads, avg_time, throughput
    AVG_TIME=$(echo "$CSV_OUTPUT" | awk -F', ' '{print $2}')
    THROUGHPUT=$(echo "$CSV_OUTPUT" | awk -F', ' '{print $3}')
    
    # Calculate speedup and efficiency (using awk to handle scientific notation)
    if [ -z "$BASELINE_TIME" ]; then
        BASELINE_TIME=$AVG_TIME
        SPEEDUP="1.00"
        EFFICIENCY="100.0"
    else
        SPEEDUP=$(awk "BEGIN {printf \"%.2f\", $BASELINE_TIME / $AVG_TIME}")
        EFFICIENCY=$(awk "BEGIN {printf \"%.1f\", ($SPEEDUP / $threads) * 100}")
    fi
    
    # Append to CSV
    echo "$threads,$AVG_TIME,$THROUGHPUT,$SPEEDUP,$EFFICIENCY" >> "$RESULT_DIR/summary.csv"
    
    echo "  Time: $AVG_TIME ms"
    echo "  Throughput: $THROUGHPUT M evals/s"
    echo "  Speedup: ${SPEEDUP}x"
    echo "  Efficiency: ${EFFICIENCY}%"
    echo ""
done

echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "✓ Benchmark complete!"
echo ""
echo "Results saved to: $RESULT_DIR"
echo ""

# Display summary table
echo "╔════════════════════════════════════════════════════════════╗"
echo "║                    Scaling Summary                         ║"
echo "╚════════════════════════════════════════════════════════════╝"
echo ""
printf "%-10s %15s %15s %12s %15s\n" "Threads" "Time (ms)" "Speedup" "Efficiency" "Throughput"
printf "%-10s %15s %15s %12s %15s\n" "-------" "---------" "-------" "----------" "-----------"

tail -n +2 "$RESULT_DIR/summary.csv" | while IFS=',' read threads time throughput speedup eff; do
    printf "%-10s %15.2e %15s %12s %15s\n" "$threads" "$time" "${speedup}x" "${eff}%" "${throughput} M/s"
done

echo ""
echo "Full results available in: $RESULT_DIR/"
echo "  - summary.csv: Machine-readable CSV data"
echo "  - results_Nt.txt: Detailed output for each thread count"
echo ""
