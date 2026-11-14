#include "store/store_config.h"

#include <vector>

namespace store {

StoreConfig MakeStoreConfig(core::ProbabilitySource source, uint64_t seed) {
  std::vector<double> demand_a_values = {5.0, 10.0, 15.0, 20.0, 25.0};
  std::vector<double> demand_b_values = {3.0, 4.0, 5.0};
  std::vector<double> lead_time_values = {1.0, 2.0, 3.0};
  std::vector<double> demand_a_probabilities = {0.05, 0.10, 0.25, 0.30, 0.30};
  std::vector<double> demand_b_probabilities = {0.50, 0.35, 0.15};
  std::vector<double> lead_time_probabilities = {0.40, 0.35, 0.25};

  if (source == core::ProbabilitySource::kRandom) {
    core::Random rng(seed);
    demand_a_values = core::RandomOutcomes(5, 1, 40, rng);
    demand_b_values = core::RandomOutcomes(3, 1, 10, rng);
    lead_time_values = core::RandomOutcomes(3, 1, 5, rng);
    demand_a_probabilities = core::RandomProbabilities(5, rng);
    demand_b_probabilities = core::RandomProbabilities(3, rng);
    lead_time_probabilities = core::RandomProbabilities(3, rng);
  }

  return StoreConfig{
      core::DiscreteDistribution(demand_a_values, demand_a_probabilities),
      core::DiscreteDistribution(demand_b_values, demand_b_probabilities),
      core::DiscreteDistribution(lead_time_values, lead_time_probabilities),
  };
}

}  // namespace store
