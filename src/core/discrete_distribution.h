// src/core/discrete_distribution.h
//
// samples from a discrete distribution defined by a probability table, and
// reports the theoretical mean and variance for validation against the
// sampled mean. 

#ifndef MODSIM_CORE_DISCRETE_DISTRIBUTION_H_
#define MODSIM_CORE_DISCRETE_DISTRIBUTION_H_

#include <cstddef>
#include <vector>

#include "core/random.h"

namespace core {

/// @brief samples from a discrete empirical distribution.

class DiscreteDistribution {
 public:
 
  /// @brief Constructs from a table of outcomes and probabilities.
  /// @param values The discrete outcomes (e.g., {2.0, 5.0, 7.0}).
  /// @param probabilities The corresponding probabilities. Must sum to 1.
  /// @throws std::invalid_argument if sizes differ, a probability is
  ///     negative, or the probabilities do not sum to 1 within 1e-6.
 
  DiscreteDistribution(std::vector<double> values,
                       std::vector<double> probabilities);

  /// @brief Draws one sample using the supplied generator.
  /// @param rng The random number generator to draw from.
  /// @return one of the values from the original table.
  
  double Sample(Random& rng) const;

  /// @brief Returns the theoretical mean of the distribution.
  /// @return The expected value, computed as sum(value * probability).
 
  double theoretical_mean() const { return theoretical_mean_; }

  /// @brief returns the theoretical variance.
  /// @return the variance.
  
  double theoretical_variance() const { return theoretical_variance_; }

  /// @brief Returns the outcome values, in the order they were supplied.
  
  const std::vector<double>& values() const { return values_; }

  /// @brief Returns the probabilities, in the order they were supplied.
  
  const std::vector<double>& probabilities() const { return probabilities_; }

 private:
  std::vector<double> values_;         ///< the raw outcomes.
  std::vector<double> probabilities_;  ///< the raw probabilities.
  std::vector<double> cdf_;            ///< cumulative probabilities.
  double theoretical_mean_ = 0.0;      ///< sum(value * probability).
  double theoretical_variance_ = 0.0;  ///< sum(probability * (value - mean)^2).
};

}  // namespace core

#endif  // MODSIM_CORE_DISCRETE_DISTRIBUTION_H_