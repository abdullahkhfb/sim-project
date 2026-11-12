#include "core/statistics.h"

#include <algorithm>
#include <cmath>

namespace core {

namespace {

// Two-sided 95% critical value of Student's t with `degrees_of_freedom`.
double TCritical95(std::size_t degrees_of_freedom) {
  static constexpr double kTable[] = {
      12.706, 4.303, 3.182, 2.776, 2.571, 2.447, 2.365, 2.306, 2.262, 2.228,
      2.201,  2.179, 2.160, 2.145, 2.131, 2.120, 2.110, 2.101, 2.093, 2.086,
      2.080,  2.074, 2.069, 2.064, 2.060, 2.056, 2.052, 2.048, 2.045, 2.042};
  if (degrees_of_freedom <= 30) {
    return kTable[degrees_of_freedom - 1];
  }
  if (degrees_of_freedom <= 40) {
    return 2.021;
  }
  if (degrees_of_freedom <= 60) {
    return 2.000;
  }
  if (degrees_of_freedom <= 120) {
    return 1.980;
  }
  return 1.960;
}

}  // namespace

void WelfordSum::Add(double x) {
  ++count_;
  max_ = count_ == 1 ? x : std::max(max_, x);
  const double delta = x - mean_;
  mean_ += delta / static_cast<double>(count_);
  m2_ += delta * (x - mean_);
}

void WelfordSum::Merge(const WelfordSum& other) {
  if (other.count_ == 0) {
    return;
  }
  if (count_ == 0) {
    *this = other;
    return;
  }
  const double n1 = static_cast<double>(count_);
  const double n2 = static_cast<double>(other.count_);
  const double delta = other.mean_ - mean_;
  m2_ += other.m2_ + delta * delta * n1 * n2 / (n1 + n2);
  mean_ += delta * n2 / (n1 + n2);
  count_ += other.count_;
  max_ = std::max(max_, other.max_);
}

double WelfordSum::variance() const {
  if (count_ < 2) {
    return 0.0;
  }
  return m2_ / static_cast<double>(count_ - 1);
}

double WelfordSum::ConfidenceInterval95() const {
  if (count_ < 2) {
    return 0.0;
  }
  const double standard_error =
      std::sqrt(variance() / static_cast<double>(count_));
  return TCritical95(count_ - 1) * standard_error;
}

}  // namespace core
