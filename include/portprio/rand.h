#pragma once

#include "parlay.h"

float xavier(int n_in, int n_out);
float seq_uniform();
float seq_normal(float mean, float stddev);
float random_uniform(parlay::random& rng, size_t seed);
float random_normal(parlay::random& rng, float mean, float stddev);
