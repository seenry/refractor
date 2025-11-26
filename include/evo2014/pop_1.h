#pragma once

#include <vector>

#include "evo2014/chr_0.h"

class Pop_1 {
public:
  std::vector<Chromosome_0> members;
  std::vector<float> fitnesses;
  float f_max;
  float f_min;
  int mindex;
  float f_shift;
  std::vector<float> probabilities;
  float prob_norm;
  std::vector<int> topology;
  std::function<float(Chromosome_0& c)> ffn;

  static int pop_size;
  static float egality;
  static float mutation_rate;
  static float mutation_scale;

  Pop_1(std::vector<int>& topology_, std::function<float(Chromosome_0& c)> ffn_);

  void first_pass();
  void renorm();
  void evaluate_fitness(int i);
  void prop_and_eval();
  int get_min();

private:
  int get_parent();
};
