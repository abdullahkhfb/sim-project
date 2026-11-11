// src/core/random.cc
//
// thin wrapper around <random> so the rest of the codebase depends on one
// header instead of the standard distribution headers.

#include "core/random.h"

namespace core {

Random::Random(std::uint64_t seed) : engine_(seed) {}

double Random::Uniform01() {
return static_cast<double>(engine_() >> 11) * 0x1.0p-53;
}

double Random::Uniform(double low, double high) {
  return low + (high - low) * Uniform01();
}

bool Random::Bernoulli(double p) {
  return Uniform01() < p;
}

}  // namespace core