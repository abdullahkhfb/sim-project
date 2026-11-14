#include "core/discrete_distribution.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

#include "core/check.h"

namespace core {

namespace {

constexpr double kProbabilityTolerance = 1e-6;

}  // namespace

bool DiscreteDistribution::IsValid(const std::vector<double>& values,
                                   const std::vector<double>& probabilities) {
  if (values.empty() || values.size() != probabilities.size()) {
    return false;
  }
  double sum = 0.0;
  for (double probability : probabilities) {
    if (probability < 0.0) {
      return false;
    }
    sum += probability;
  }
  return std::abs(sum - 1.0) <= kProbabilityTolerance;
}

DiscreteDistribution::DiscreteDistribution(std::vector<double> values,
                                           std::vector<double> probabilities)
    : values_(std::move(values)), probabilities_(std::move(probabilities)) {
  if (!IsValid(values_, probabilities_)) {
    Die("DiscreteDistribution: invalid value/probability table");
  }

  double running_sum = 0.0;
  for (double probability : probabilities_) {
    running_sum += probability;
    cdf_.push_back(running_sum);
  }
  cdf_.back() = 1.0;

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
  // upper_bound gives the half-open buckets [cdf[i-1], cdf[i]).
  const auto it = std::upper_bound(cdf_.begin(), cdf_.end(), u);
  return values_[static_cast<std::size_t>(it - cdf_.begin())];
}

std::vector<double> RandomOutcomes(int count, int low, int high, Random& rng) {
  if (count < 1 || count > high - low + 1) {
    Die("RandomOutcomes: cannot draw that many distinct outcomes");
  }
  std::vector<double> candidates;
  for (int x = low; x <= high; ++x) {
    candidates.push_back(x);
  }
  std::vector<double> outcomes;
  for (int i = 0; i < count; ++i) {
    const int remaining = static_cast<int>(candidates.size());
    const int pick =
        std::min(remaining - 1, static_cast<int>(rng.Uniform01() * remaining));
    outcomes.push_back(candidates[static_cast<std::size_t>(pick)]);
    candidates.erase(candidates.begin() + pick);
  }
  std::sort(outcomes.begin(), outcomes.end());
  return outcomes;
}

std::vector<double> RandomProbabilities(int size, Random& rng) {
  std::vector<double> probabilities(size);
  double sum = 0.0;
  for (double& probability : probabilities) {
    probability = rng.Uniform(0.1, 1.0);
    sum += probability;
  }
  for (double& probability : probabilities) {
    probability /= sum;
  }
  return probabilities;
}

}  // namespace core
