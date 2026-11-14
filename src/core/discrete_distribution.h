// Discrete distributions defined by a probability table.

#ifndef MODSIM_CORE_DISCRETE_DISTRIBUTION_H_
#define MODSIM_CORE_DISCRETE_DISTRIBUTION_H_

#include <vector>

#include "core/random.h"

namespace core {

// Where the probabilities of a model's tables come from.
enum class ProbabilitySource {
  kSpecification,  // The tables given in the project description.
  kRandom,         // Outcomes and probabilities drawn from a seeded generator.
};

// Samples from a table of outcomes and their probabilities and reports the
// theoretical mean and variance of that table.
class DiscreteDistribution {
 public:
  // Returns true if the table is non-empty, both lists have the same size, no
  // probability is negative and the probabilities sum to 1 within 1e-6.
  static bool IsValid(const std::vector<double>& values,
                      const std::vector<double>& probabilities);

  // Terminates the program unless IsValid(values, probabilities).
  DiscreteDistribution(std::vector<double> values,
                       std::vector<double> probabilities);

  // Draws one of the outcomes using `rng`.
  double Sample(Random& rng) const;

  double theoretical_mean() const { return theoretical_mean_; }
  double theoretical_variance() const { return theoretical_variance_; }
  const std::vector<double>& values() const { return values_; }
  const std::vector<double>& probabilities() const { return probabilities_; }

 private:
  std::vector<double> values_;
  std::vector<double> probabilities_;
  std::vector<double> cdf_;
  double theoretical_mean_ = 0.0;
  double theoretical_variance_ = 0.0;
};

// Returns `count` distinct integers drawn uniformly from [low, high], in
// increasing order. Requires count <= high - low + 1.
std::vector<double> RandomOutcomes(int count, int low, int high, Random& rng);

// Returns `size` strictly positive probabilities summing to 1, built from
// weights drawn uniformly from [0.1, 1) with `rng`.
std::vector<double> RandomProbabilities(int size, Random& rng);

}  // namespace core

#endif  // MODSIM_CORE_DISCRETE_DISTRIBUTION_H_
