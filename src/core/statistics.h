// Running sample statistics.

#ifndef MODSIM_CORE_STATISTICS_H_
#define MODSIM_CORE_STATISTICS_H_

#include <cstddef>

namespace core {

// Accumulates count, mean, sample variance and maximum with Welford's
// algorithm.
class WelfordSum {
 public:
  void Add(double x);

  // Adds all samples of `other`, as if each had been passed to Add.
  void Merge(const WelfordSum& other);

  std::size_t count() const { return count_; }
  double mean() const { return mean_; }
  double max() const { return max_; }

  // Returns the unbiased sample variance, or 0 with fewer than two samples.
  double variance() const;

  // Returns the half-width of the 95% confidence interval of the mean using
  // Student's t distribution, or 0 with fewer than two samples.
  double ConfidenceInterval95() const;

 private:
  std::size_t count_ = 0;
  double mean_ = 0.0;
  double m2_ = 0.0;
  double max_ = 0.0;
};

}  // namespace core

#endif  // MODSIM_CORE_STATISTICS_H_
