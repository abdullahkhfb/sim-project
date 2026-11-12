// Seeded random number generation shared by every model.

#ifndef MODSIM_CORE_RANDOM_H_
#define MODSIM_CORE_RANDOM_H_

#include <cstdint>
#include <random>

namespace core {

// Reproducible pseudo-random generator: equal seeds give equal streams.
class Random {
 public:
  explicit Random(uint64_t seed);

  // Returns a uniform double in [0, 1).
  double Uniform01();

  // Returns a uniform double in [low, high).
  double Uniform(double low, double high);

  // Returns true with probability `p`, which must lie in [0, 1].
  bool Bernoulli(double p);

 private:
  std::mt19937_64 engine_;
};

}  // namespace core

#endif  // MODSIM_CORE_RANDOM_H_
