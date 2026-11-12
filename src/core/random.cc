#include "core/random.h"

namespace core {

namespace {

constexpr double kTwoToMinus53 = 1.0 / 9007199254740992.0;

}  // namespace

Random::Random(uint64_t seed) : engine_(seed) {}

double Random::Uniform01() {
  return static_cast<double>(engine_() >> 11) * kTwoToMinus53;
}

double Random::Uniform(double low, double high) {
  return low + (high - low) * Uniform01();
}

bool Random::Bernoulli(double p) { return Uniform01() < p; }

}  // namespace core
