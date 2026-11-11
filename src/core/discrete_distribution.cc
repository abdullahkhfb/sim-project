// src/core/discrete_distribution.cc

#include "core/discrete_distribution.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace core {

DiscreteDistribution::DiscreteDistribution(
    
    std::vector<double> values, std::vector<double> probabilities) 
    : values_(std::move(values)), probabilities_(std::move(probabilities)) {

  if (values_.empty() || values_.size() != probabilities_.size()) {
    throw std::invalid_argument(
        "DiscreteDistribution: mismatched value/probability list");
  }

  cdf_.reserve(probabilities_.size());
  double running_probability = 0.0;
  for (std::size_t i = 0; i < probabilities_.size(); ++i) {
    if (probabilities_[i] < 0.0) {
      throw std::invalid_argument(
          "DiscreteDistribution: negative probability");
    }
    running_probability += probabilities_[i];
    cdf_.push_back(running_probability);
  }

  // Use a tolerance because floating-point addition is not exact.
  if (std::abs(running_probability - 1.0) > 1e-6) {
    throw std::invalid_argument(
        "DiscreteDistribution: probabilities must sum to 1");
  }

  for (std::size_t i = 0; i < values_.size(); ++i) {
    theoretical_mean_ += values_[i] * probabilities_[i];
  }
  for (std::size_t i = 0; i < values_.size(); ++i) {
    const double delta = values_[i] - theoretical_mean_;
    theoretical_variance_ += probabilities_[i] * delta * delta;
  }
}

double DiscreteDistribution::Sample(Random& rng) const {
  
    const double u = rng.Uniform01();

  // upper_bound ensures half-open interval semantics [cdf[j-1], cdf[j]).
  // lower_bound would incorrectly include the boundary in the lower bucket.
  auto it = std::upper_bound(cdf_.begin(), cdf_.end(), u);

  std::size_t index = static_cast<std::size_t>(it - cdf_.begin());

  // Guard against floating-point edge cases where u is extremely close to 1.
  if (index >= values_.size()) {
    index = values_.size() - 1;
  }

  return values_[index];
}

}  // namespace core