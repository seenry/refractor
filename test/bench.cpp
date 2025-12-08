#include <chrono>
#include <iostream>
#include <vector>
#include <cmath>
#include <iomanip>
#include <cstdlib>

#include "evo2014.h"
#include "portprio/rand.h"
#include "parlay/parallel.h"

// Rastrigin function generator
auto get_rastrigin(std::vector<float> shift) {
  auto rastrigin = [shift](Chromosome_0& c) {
    float A = 10.0f;
    float sum = 0.0f;
    int n = c.topology[1];
    for (int i = 0; i < n; i++) {
      float x = c.genome[0].d[0][i] - shift[i];
      sum += (x * x) - A * std::cosf(2.0f * 3.14159265f * x);
    }

    // sum = parlay::reduce(parlay::tabulate(n, [&](size_t i) {
    //   float x = c.genome[0].d[0][i] - shift[i];
    //   return (x * x) - A * std::cosf(2.0f * 3.14159265f * x);
    // }));

    float r = A * static_cast<float>(n) + sum;
    return -r;
  };
  return rastrigin;
}

// Benchmark configuration
struct BenchConfig {
  int pop_size;
  int dimensions;
  int generations;
  int elite;
  int num_threads;
  std::string name;
};

// Benchmark result
struct BenchResult {
  double time_ms;
  float best_fitness;
  float avg_fitness;
  float worst_fitness;
  long long total_evals;
  double evals_per_sec;
};

// Run a single benchmark
BenchResult run_benchmark(const BenchConfig& config, bool verbose = true) {
  // Note: Thread count must be set via PARLAY_NUM_THREADS environment variable
  // before the program starts, as ParlayLib initializes workers at startup
  
  // Calculate mutation scale based on dimensions
  float mutation_scale = 1.0f + std::sqrt(static_cast<float>(config.dimensions));
  
  // Setup
  Pop_0::pop_size = config.pop_size;
  Pop_0::elite = config.elite;
  Pop_0::mutation_scale = mutation_scale;
  
  std::vector<int> topology = {1, config.dimensions};
  
  // Generate random optimum
  std::vector<float> opt(config.dimensions);
  for (int i = 0; i < config.dimensions; i++) {
    opt[i] = (float)(i % 4) * 0.25f - 0.5f;
  }
  
  auto fitness_fn = get_rastrigin(opt);
  
  // Start timing
  auto start = std::chrono::high_resolution_clock::now();
  
  // Run evolution
  Pop_0 population(12345, topology);
  population.evaluate_fitness(fitness_fn);
  population.sort();
  
  for (int gen = 0; gen < config.generations; gen++) {
    population.crossover_and_mutate();
    population.evaluate_fitness(fitness_fn);
    population.sort();
  }
  
  // End timing
  auto end = std::chrono::high_resolution_clock::now();
  auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
  
  // Calculate statistics
  float best_fitness = population.fitnesses[0];
  float avg_fitness = 0.0f;
  for (int i = 0; i < config.pop_size; i++) {
    avg_fitness += population.fitnesses[i];
  }
  avg_fitness /= config.pop_size;
  
  float worst_fitness = population.fitnesses[config.pop_size - 1];
  
  // Calculate total evaluations
  long long total_evals = (long long)(config.generations + 1) * config.pop_size;
  double time_ms = duration.count() / 1000.0;
  double evals_per_sec = (double)total_evals / (duration.count() / 1000000.0);
  
  BenchResult result = {
    time_ms,
    best_fitness,
    avg_fitness,
    worst_fitness,
    total_evals,
    evals_per_sec
  };
  
  // Print results
  if (verbose) {
    std::cout << "\n" << config.name << "\n";
    std::cout << std::string(60, '-') << "\n";
    std::cout << "Population Size:    " << config.pop_size << "\n";
    std::cout << "Dimensions:         " << config.dimensions << "\n";
    std::cout << "Generations:        " << config.generations << "\n";
    std::cout << "Elite Count:        " << config.elite << "\n";
    std::cout << "Mutation Scale:     " << mutation_scale << "\n";
    std::cout << "Threads:            " << config.num_threads << "\n";
    std::cout << "\nResults:\n";
    std::cout << "Best Fitness:       " << std::fixed << std::setprecision(6) << best_fitness << "\n";
    std::cout << "Average Fitness:    " << std::fixed << std::setprecision(6) << avg_fitness << "\n";
    std::cout << "Worst Fitness:      " << std::fixed << std::setprecision(6) << worst_fitness << "\n";
    std::cout << "\nPerformance:\n";
    std::cout << "Time Elapsed:       " << std::fixed << std::setprecision(2) << time_ms << " ms\n";
    std::cout << "Total Evaluations:  " << total_evals << "\n";
    std::cout << "Evals/Second:       " << std::fixed << std::setprecision(0) << evals_per_sec << "\n";
    std::cout << std::string(60, '-') << "\n";
  }
  
  return result;
}

// Run scaling benchmark
void run_scaling_benchmark(bool csv_only = false) {
  if (!csv_only) {
    std::cout << "\n╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║              Thread Scaling Benchmark                      ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════╝\n\n";
    
    // Get current thread count
    int current_threads = parlay::num_workers();
    std::cout << "Currently running with " << current_threads << " thread(s).\n";
    std::cout << "Note: To test with different thread counts, set PARLAY_NUM_THREADS before running.\n\n";
    
    std::cout << "Example usage:\n";
    std::cout << "  PARLAY_NUM_THREADS=1 ./bench --scaling > results_1t.txt\n";
    std::cout << "  PARLAY_NUM_THREADS=2 ./bench --scaling > results_2t.txt\n";
    std::cout << "  PARLAY_NUM_THREADS=4 ./bench --scaling > results_4t.txt\n";
    std::cout << "  PARLAY_NUM_THREADS=8 ./bench --scaling > results_8t.txt\n\n";
  }
  
  int current_threads = parlay::num_workers();
  
  // Benchmark configuration (scale with thread count for better scaling)
  // Rule of thumb: at least 1000-10000 work items per thread
  int pop_size = 1024;
  int dimensions = 1024;
  int generations = 32;
  
  if (!csv_only) {
    std::cout << "Benchmark Configuration:\n";
    std::cout << "  Population: " << pop_size << "\n";
    std::cout << "  Dimensions: " << dimensions << "\n";
    std::cout << "  Generations: " << generations << "\n";
    std::cout << "  Threads: " << current_threads << "\n\n";
  }
  
  BenchConfig config = {
    pop_size,
    dimensions,
    generations,
    1,
    current_threads,
    "Scaling Benchmark"
  };
  
  // Run multiple times and take average
  const int runs = 7;
  std::vector<double> times;
  
  if (!csv_only) {
    std::cout << "Running " << runs << " trials...\n";
  }

  int warm = 5;
  for (int i = 0; i < warm; i++) {
    BenchResult r = run_benchmark(config, false);
    (void) r;
  }
  
  for (int run = 0; run < runs; run++) {
    if (!csv_only) {
      std::cout << "  Trial " << (run + 1) << "/" << runs << "..." << std::flush;
    }
    BenchResult result = run_benchmark(config, false);
    times.push_back(result.time_ms);
    if (!csv_only) {
      std::cout << " " << std::fixed << std::setprecision(2) << result.time_ms << " ms\n";
    }
  }
  
  // Calculate statistics
  double sum = 0, min_time = times[0], max_time = times[0];
  for (double t : times) {
    sum += t;
    min_time = std::min(min_time, t);
    max_time = std::max(max_time, t);
  }
  double avg_time = sum / runs;
  
  // Calculate standard deviation
  double sq_sum = 0;
  for (double t : times) {
    sq_sum += (t - avg_time) * (t - avg_time);
  }
  double std_dev = std::sqrt(sq_sum / runs);
  
  long long total_evals = (long long)(generations + 1) * pop_size;
  double evals_per_sec = (double)total_evals / (avg_time / 1000.0);
  
  if (csv_only) {
    // Output only CSV format: threads, avg_ms, throughput_M
    std::cout << current_threads << ", " << std::setprecision(3) << avg_time << ", " 
              << std::setprecision(3) << (evals_per_sec / 1000000.0) << "\n";
  } else {
    std::cout << "\n" << std::string(60, '=') << "\n";
    std::cout << "Results Summary:\n";
    std::cout << std::string(60, '-') << "\n";
    std::cout << "Threads:            " << current_threads << "\n";
    std::cout << "Average Time:       " << std::fixed << std::setprecision(2) << avg_time << " ms\n";
    std::cout << "Min Time:           " << min_time << " ms\n";
    std::cout << "Max Time:           " << max_time << " ms\n";
    std::cout << "Std Deviation:      " << std_dev << " ms\n";
    std::cout << "Throughput:         " << std::setprecision(0) << evals_per_sec << " evals/s\n";
    std::cout << "Throughput:         " << std::setprecision(2) << (evals_per_sec / 1000000.0) << " M evals/s\n";
    std::cout << std::string(60, '=') << "\n\n";
    
    // Output in CSV format for easy comparison
    std::cout << "CSV Format (threads, avg_ms, throughput_M):\n";
    std::cout << current_threads << ", " << std::setprecision(3) << avg_time << ", " 
              << std::setprecision(3) << (evals_per_sec / 1000000.0) << "\n\n";
  }
}

int main(int argc, char** argv) {
  // Parse command line arguments
  if (argc > 1) {
    if (std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h") {
      std::cout << "\nUsage: " << argv[0] << " [options]\n\n";
      std::cout << "Options:\n";
      std::cout << "  --scaling, -s          Run thread scaling benchmark\n";
      std::cout << "  --csv-only             Output only CSV data (use with --scaling)\n";
      std::cout << "  --help, -h             Show this help message\n\n";
      std::cout << "Custom benchmark:\n";
      std::cout << "  " << argv[0] << " [pop_size] [dimensions] [generations]\n";
      std::cout << "  Example: " << argv[0] << " 512 32 100\n\n";
      std::cout << "Thread control:\n";
      std::cout << "  Set PARLAY_NUM_THREADS environment variable to control parallelism.\n";
      std::cout << "  Example: PARLAY_NUM_THREADS=4 " << argv[0] << " --scaling\n";
      std::cout << "  Example: PARLAY_NUM_THREADS=4 " << argv[0] << " --scaling --csv-only\n\n";
      std::cout << "Default benchmarks will run if no arguments provided.\n\n";
      return 0;
    }
    
    // Check for --csv-only flag
    bool csv_only = false;
    for (int i = 1; i < argc; i++) {
      if (std::string(argv[i]) == "--csv-only") {
        csv_only = true;
        break;
      }
    }

    if (!csv_only) {
      std::cout << "\n";
      std::cout << "╔════════════════════════════════════════════════════════════╗\n";
      std::cout << "║         evo_i_0 Genetic Algorithm Benchmark Suite          ║\n";
      std::cout << "╚════════════════════════════════════════════════════════════╝\n";
    }
    
    if (std::string(argv[1]) == "--scaling" || std::string(argv[1]) == "-s") {
      run_scaling_benchmark(csv_only);
      return 0;
    }
    
    if (argc >= 4) {
      int dimensions = std::stoi(argv[2]);
      BenchConfig custom = {
        std::stoi(argv[1]),  // pop_size
        dimensions,          // dimensions
        std::stoi(argv[3]),  // generations
        1,                   // elite
        0,                   // num_threads (not used)
        "Custom Benchmark"
      };
      run_benchmark(custom);
      return 0;
    }
  }
  
  // Default benchmark suite
  std::vector<BenchConfig> benchmarks = {
    {128, 16, 100, 1, 0, "Small Population (128x16)"},
    {256, 16, 100, 1, 0, "Medium Population (256x16)"},
    {512, 16, 100, 1, 0, "Large Population (512x16)"},
    {256, 32, 100, 1, 0, "High Dimensional (256x32)"},
    {256, 64, 100, 1, 0, "Very High Dimensional (256x64)"},
    {256, 16, 50,  1, 0, "Short Run (256x16x50)"},
    {256, 16, 200, 1, 0, "Long Run (256x16x200)"},
    {256, 16, 100, 5, 0, "High Elite Count (256x16, elite=5)"},
  };
  
  for (const auto& config : benchmarks) {
    run_benchmark(config);
  }
  
  std::cout << "\n✓ Benchmark suite completed successfully!\n";
  std::cout << "\nTip: Run with --scaling to see thread scaling analysis.\n\n";
  
  return 0;
}
