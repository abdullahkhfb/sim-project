#include <cstddef>
#include <cstdio>
#include <vector>

#include "core/discrete_distribution.h"
#include "core/random.h"

namespace {

void ReportSampleStatistics(const core::DiscreteDistribution& dist, core::Random& rng, int samples) {
  
  const auto& values = dist.values();
  std::vector<int> counts(values.size(), 0);
  double sum = 0.0;
  for (int i = 0; i < samples; ++i) {
    
    const double v = dist.Sample(rng);
    sum += v;

    for (std::size_t j = 0; j < values.size(); ++j) {
      if (values[j] == v) {
        ++counts[j];
        break;
      }
    }
  }
  std::printf("%8s %14s %14s\n", "value", "theoretical", "empirical");

  for (std::size_t j = 0; j < values.size(); ++j) {
    
    const double theoretical = dist.probabilities()[j];
    
    const double empirical =
       
    static_cast<double>(counts[j]) / static_cast<double>(samples);
    
    std::printf("%8.2f %14.4f %14.4f\n", values[j], theoretical, empirical);
  }
  
  const double sampled_mean = sum / static_cast<double>(samples);
  std::printf("Theoretical mean: %.4f\n", dist.theoretical_mean());
  std::printf("Sampled mean:     %.4f\n", sampled_mean);
}

}  // namespace

int main() {
  const core::DiscreteDistribution interarrival({2.0, 5.0, 7.0},
                                                {0.15, 0.25, 0.60});
  core::Random rng(42);
  std::printf("Clinic Table 1 (inter-arrival times, 100000 samples)\n");
  ReportSampleStatistics(interarrival, rng, 100000);
  return 0;
}