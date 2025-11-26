#include "evo2014/pop_1.h"

#include <limits>

#include "portprio/rand.h"
#include "portprio/misc.h"

int Pop_1::pop_size = 0;
float Pop_1::egality = 0.10f;
float Pop_1::mutation_rate = 0.05f;
float Pop_1::mutation_scale = 1.0f;

Pop_1::Pop_1(std::vector<int>& topology_, std::function<float(Chromosome_0& c)> ffn_) {
  topology = topology_;

  members.resize(pop_size);
  fitnesses.resize(pop_size);
  probabilities.resize(pop_size);
  for (int i = 0; i < pop_size; i++) {
    members[i] = Chromosome_0(parlay::random(std::rand()), topology);
    fitnesses[i] = 0.0f;
  }

  ffn = ffn_;
}

void Pop_1::first_pass() {
  f_max = std::numeric_limits<float>::lowest();
  f_min = std::numeric_limits<float>::max();
  mindex = -1;
  for (int i = 0; i < pop_size; i++) {
    fitnesses[i] = ffn(members[i]);
    if (fitnesses[i] > f_max) {
      f_max = fitnesses[i];
    }
    if (fitnesses[i] < f_min) {
      f_min = fitnesses[i];
      mindex = i;
    }
  }
  renorm();
}

void Pop_1::renorm() {
  // (f - m) * (1 - e) + (M - m) * e
  // f - m + eM - ef

  // f - m |-> (m-m, M-m]
  //       |-> (0, M-m]
  // += e(M-f) |-> (e(M-m), M-m + e(M-M)
  //           |-> (e(M-m), M-m]
  f_shift = egality * f_max - f_min;
  prob_norm = 0.0f;
  for (int i = 0; i < pop_size; i++) {
    probabilities[i] =
      fitnesses[i] * (1.0f - egality) + f_shift;
    prob_norm += probabilities[i];
  }
}

void Pop_1::evaluate_fitness(int i) {
  fitnesses[i] = ffn(members[i]);

  if (fitnesses[i] > f_max) {
    f_max = fitnesses[i];
    renorm();
  } else if (fitnesses[i] < f_min) {
    f_min = fitnesses[i];
    mindex = i;
    renorm();
  } else {
    prob_norm -= probabilities[i];
    probabilities[i] = fitnesses[i] * (1.0f - egality) + f_shift;
    prob_norm += probabilities[i];
  }
}

int Pop_1::get_parent() {
  float p = seq_uniform() * prob_norm;
  for (int i = 0; i < pop_size; i++) {
    p -= probabilities[i];
    if (p <= 0.0f) {
      return i;
    }
  }
  return pop_size - 1;
}

int Pop_1::get_min() {
  int min_idx = 0;
  float min_val = fitnesses[0];
  for (int i = 1; i < pop_size; i++) {
    if (fitnesses[i] < min_val) {
      min_val = fitnesses[i];
      min_idx = i;
    }
  }
  return min_idx;
}

void Pop_1::prop_and_eval() {
  int p_1, p_2;
  p_1 = get_parent();
  do {
    p_2 = get_parent();
  } while (p_1 == p_2);

  int replace = mindex;

  if (replace == p_1) {
    members[replace].crossover(members[p_2].genome);
  } else if (replace == p_2) {
    members[replace].crossover(members[p_1].genome);
  } else {
    members[replace].genome = members[p_1].genome;
    members[replace].crossover(members[p_2].genome);
  }
  members[replace].mutate(mutation_rate, mutation_scale);

  // EVALUATE
  fitnesses[replace] = ffn(members[replace]);

  if (fitnesses[replace] < f_min) {
    f_min = fitnesses[replace];
    mindex = replace;
  } else {
    mindex = get_min();
    f_min = fitnesses[mindex];
  }
  if (fitnesses[replace] > f_max) {
    f_max = fitnesses[replace];
  }
  renorm();
}
