#include "clinic/clinic_config.h"

#include <vector>

namespace clinic {

namespace {

constexpr double kNurseServiceMiddleAge = 2.0;
constexpr double kNurseServiceElderly = 4.0;

}  // namespace

ClinicConfig MakeClinicConfig(core::ProbabilitySource source, uint64_t seed) {
  std::vector<double> interarrival_values = {2.0, 5.0, 7.0, 10.0};
  std::vector<double> exam_middle_age_values = {5.0, 7.0, 10.0};
  std::vector<double> exam_elderly_values = {7.0, 10.0, 15.0};
  std::vector<double> interarrival_probabilities = {0.15, 0.25, 0.30, 0.30};
  std::vector<double> exam_middle_age_probabilities = {0.20, 0.40, 0.40};
  std::vector<double> exam_elderly_probabilities = {0.20, 0.50, 0.30};

  if (source == core::ProbabilitySource::kRandom) {
    core::Random rng(seed);
    interarrival_values = core::RandomOutcomes(4, 1, 15, rng);
    exam_middle_age_values = core::RandomOutcomes(3, 2, 20, rng);
    exam_elderly_values = core::RandomOutcomes(3, 2, 25, rng);
    interarrival_probabilities = core::RandomProbabilities(4, rng);
    exam_middle_age_probabilities = core::RandomProbabilities(3, rng);
    exam_elderly_probabilities = core::RandomProbabilities(3, rng);
  }

  return ClinicConfig{
      core::DiscreteDistribution(interarrival_values,
                                 interarrival_probabilities),
      core::DiscreteDistribution({kNurseServiceMiddleAge}, {1.0}),
      core::DiscreteDistribution({kNurseServiceElderly}, {1.0}),
      core::DiscreteDistribution(exam_middle_age_values,
                                 exam_middle_age_probabilities),
      core::DiscreteDistribution(exam_elderly_values,
                                 exam_elderly_probabilities),
  };
}

}  // namespace clinic
