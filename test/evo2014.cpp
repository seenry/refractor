#include "test.h"

#include "evo2014.h"

#include "portprio/rand.h"

TESTCASE(chr_0_0) {
  std::vector<int> topology = {3, 5, 2};
  parlay::random rng(67);
  Chromosome_0 c(rng, topology);
  ASSERT(c.genome.size() == topology.size() - 1);
  ASSERT(c.genome[0].dims[0] == topology[0]);
  ASSERT(c.genome[0].dims[1] == topology[1]);
  ASSERT(c.genome[1].dims[0] == topology[1]);
  ASSERT(c.genome[1].dims[1] == topology[2]);
  ASSERT(c.genome[0].dims[0] == c.genome[0].d.size());
  ASSERT(c.genome[0].dims[1] == c.genome[0].d[0].size());
  ASSERT(c.genome[1].dims[0] == c.genome[1].d.size());
  ASSERT(c.genome[1].dims[1] == c.genome[1].d[0].size());

  return 0;
}

TESTCASE(chr_0_cross_stats) {
  int seed = std::rand();

  std::vector<int> topology = {1000, 1000};
  parlay::random rng(seed);
  Chromosome_0 c0(rng.fork(0), topology);
  Chromosome_0 c1(rng.fork(1), topology);
  std::vector<Matrix> before = c0.genome;
  c0.crossover(c1.genome);

  int changed = 0;
  for (int layer = 0; layer + 1 < topology.size(); layer++) {
    for (int r = 0; r < topology[layer]; r++) {
      for (int c = 0; c < topology[layer + 1]; c++) {
        if (!F_EQ(c0.genome[layer].d[r][c], before[layer].d[r][c])) {
          changed++;
        }
      }
    }
  }
  float change_rate = static_cast<float>(changed) /
                      static_cast<float>(topology[0] * topology[1]);

  char err_msg[256];
  snprintf(err_msg, 256, "  expected rate = 0.5\n       got rate = %f", change_rate);
  ASSERT_BLAME(std::abs(change_rate - 0.5f) < 0.01f, err_msg);

  return 0;
}

TESTCASE(chr_0_mutate_stats) {
  int seed = std::rand();

  std::vector<int> topology = {2, 5, 3, 1, 10};
  parlay::random rng(seed);
  int n = 10000;
  float m_rate = 0.1f;
  float m_scale = 1.0f;
  std::vector<Chromosome_0> chromosomes(n);
  for (int i = 0; i < n; i++) {
    chromosomes[i] = Chromosome_0(topology);
    chromosomes[i].base_rng = rng.fork(i);

    chromosomes[i].mutate(m_rate, m_scale);
  }
  
  for (int layer = 0; layer + 1 < topology.size(); layer++) {
    int h = topology[layer];
    int w = topology[layer + 1];
    std::vector<float> diffs;
    diffs.reserve(n * w * h * m_rate);
    for (int i = 0; i < n; i++) {
      for (int r = 0; r < h; r++) {
        for (int c = 0; c < w; c++) {
          float after = chromosomes[i].genome[layer].d[r][c];
          if (!F_EQ(after, 0.0f)) {
            diffs.push_back(after);
          }
        }
      }
    }
    float mean = 0.0f;
    for (float d : diffs) {
      mean += d;
    }
    mean /= static_cast<float>(diffs.size());
    float var = 0.0f;
    for (float d : diffs) {
      float diff = d - mean;
      var += diff * diff;
    }
    var /= static_cast<float>(diffs.size());
    float expected_var = xavier(topology[layer], topology[layer + 1]) * m_scale;

    char err_msg[256];
    snprintf(err_msg, 256, "  expected var ~= %f\n       got var  = %f\n", expected_var, var);
    ASSERT_BLAME(std::abs(var - expected_var) < 0.05f * expected_var, err_msg);
    float empirical_rate = static_cast<float>(diffs.size()) / static_cast<float>(n * w * h);
    snprintf(err_msg, 256, "  expected rate ~= %f\n       got rate  = %f\n", m_rate, empirical_rate);
    ASSERT_BLAME(std::abs(empirical_rate - m_rate) < 0.05f * m_rate, err_msg);
  }

  return 0;
}

int n_dimensions = 1024;
std::vector<float> ref = []() {
  std::vector<float> v(n_dimensions);
  for (int i = 0; i < n_dimensions; i++) {
    v[i] = (float)(i % 17) / 16.0f * 5.0f - 2.5f;
  }
  return v;
}();
auto get_restrigin() {
  auto rastrigin = [](Chromosome_0& c) {
    float A = 10.0f;
    float sum = 0.0f;
    int n = c.topology[1];
    for (int i = 0; i < n; i++) {
      float x = c.genome[0].d[0][i] - ref[i];
      sum += (x * x) - A * std::cosf(2.0f * 3.14159265f * x);
    }

    float r = A * static_cast<float>(n) + sum;
    return -r;
  };

  return rastrigin;
}
// int integration_test_pop_size = 512;
// int integration_n_gens = 128;
int integration_test_pop_size = 1024;
int integration_n_gens = 1024;
float f_dimensions = static_cast<float>(n_dimensions);
std::vector<int> integration_topology = { 1, n_dimensions };
float integration_m_scale = 1.0f;
auto rast = get_restrigin();
TESTCASE(evo_i_0) {
  printf("\n");
  
  Pop_0::pop_size = integration_test_pop_size;
  Pop_0::elite = integration_test_pop_size / 10;
  Pop_0::mutation_scale = integration_m_scale;
  Pop_0 population(67, integration_topology);

  std::vector<float> pop_fit(integration_n_gens);
  std::vector<float> best_fit(integration_n_gens);
  std::vector<float> worst_fit(integration_n_gens);
  int gen = 0;
  population.evaluate_fitness(rast);
  best_fit[gen] = -999999.0f;
  worst_fit[gen] = 999999.0f;
  pop_fit[gen] = 0.0f;
  for (int i = 0; i < Pop_0::pop_size; i++) {
    pop_fit[gen] += population.fitnesses[i];
    if (population.fitnesses[i] > best_fit[gen]) {
      best_fit[gen] = population.fitnesses[i];
    }
    if (population.fitnesses[i] < worst_fit[gen]) {
      worst_fit[gen] = population.fitnesses[i];
    }
  }
  gen++;
  population.sort();
  std::vector<float> before = population.fitnesses;
  population.crossover_and_mutate();
  for (; gen < integration_n_gens; gen++) {
    population.evaluate_fitness(rast);

    best_fit[gen] = -999999.0f;
    worst_fit[gen] = 999999.0f;
    pop_fit[gen] = 0.0f;
    for (int i = 0; i < Pop_0::pop_size; i++) {
      pop_fit[gen] += population.fitnesses[i];
      if (population.fitnesses[i] > best_fit[gen]) {
        best_fit[gen] = population.fitnesses[i];
      }
      if (population.fitnesses[i] < worst_fit[gen]) {
        worst_fit[gen] = population.fitnesses[i];
      }
    }

    if (gen + 1 < integration_n_gens) {
      population.sort();
      population.crossover_and_mutate();
    }
  }

  printf("normalized best_i: %f\n", best_fit[0] / f_dimensions);
  printf("normalized best_f:  %f\n", best_fit[integration_n_gens - 1] / f_dimensions);
  ASSERT(1 == 1);

  FILE* f = fopen("par.csv", "w");
  fprintf(f, "# gen, best_fit, avg_fit, worst_fit\n");
  for (int g = 0; g < integration_n_gens; g++) {
    fprintf(f, "(%d, %f, %f, %f)\n", g, best_fit[g], pop_fit[g] / static_cast<float>(Pop_0::pop_size), worst_fit[g]);
  }
  fclose(f);

  return 0;
}

TESTCASE(evo_i_1) {
  printf("\n");
  Pop_1::pop_size = integration_test_pop_size;
  Pop_1::mutation_scale = integration_m_scale;

  Pop_1 population(integration_topology, rast);
  int gen = 0;
  population.first_pass();

  std::vector<float> pop_fit(integration_n_gens);
  std::vector<float> best_fit(integration_n_gens);
  std::vector<float> worst_fit(integration_n_gens);
  for (int i = 0; i < Pop_1::pop_size; i++) {
    pop_fit[gen] += population.fitnesses[i];
  }
  best_fit[gen] = population.f_max;
  worst_fit[gen] = population.f_min;
  gen++;
  
  std::vector<float> before = population.fitnesses;
  for (int i = 0; i < Pop_1::pop_size; i++) {
    population.prop_and_eval();
  }

  for (; gen + 1 < integration_n_gens; gen++) {
    for (int i = 0; i < Pop_1::pop_size; i++) {
      pop_fit[gen] += population.fitnesses[i];
    }
    best_fit[gen] = population.f_max;
    worst_fit[gen] = population.f_min;
    for (int i = 0; i < Pop_1::pop_size; i++) {
      population.prop_and_eval();
    }
  }
  for (int i = 0; i < Pop_1::pop_size; i++) {
    pop_fit[gen] += population.fitnesses[i];
  }
  best_fit[gen] = population.f_max;
  worst_fit[gen] = population.f_min;

  // float improvement = 0.0f;
  // for (int i = 0; i < Pop_1::pop_size; i++) {
  //   improvement += population.fitnesses[i] - before[i];
  // }
  // improvement /= static_cast<float>(Pop_1::pop_size);
  // printf("improvement: %f\n", improvement);
  printf("normalized best_i: %f\n", best_fit[0] / f_dimensions);
  printf("normalized best_f:  %f\n", best_fit[integration_n_gens - 1] / f_dimensions);
  ASSERT(1 == 1);

  FILE* f = fopen("seq.csv", "w");
  fprintf(f, "# gen, best_fit, avg_fit, worst_fit\n");
  for (int g = 0; g < integration_n_gens; g++) {
    fprintf(f, "(%d, %f, %f, %f)\n", g, best_fit[g], pop_fit[g] / static_cast<float>(Pop_1::pop_size), worst_fit[g]);
  }
  fclose(f);

  return 0;
}
