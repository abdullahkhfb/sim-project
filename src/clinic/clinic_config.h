// Configuration and probability tables of the medical clinic model.

#ifndef MODSIM_CLINIC_CLINIC_CONFIG_H_
#define MODSIM_CLINIC_CLINIC_CONFIG_H_

#include <cstdint>

#include "core/discrete_distribution.h"

namespace clinic {

enum class PatientType {
  kMiddleAge,  // Younger than 60.
  kElderly,    // Older than 60.
};

// A middle-age patient whose accumulated queueing time exceeds
// `balk_wait_threshold` leaves with probability `balk_probability`.
//
// Doctor A examines middle-age patients. Doctor B examines elderly patients
// and helps with middle-age patients when no elderly patient is waiting.
// Doctors beyond the second (question 8) examine middle-age patients only.
struct ClinicConfig {
  core::DiscreteDistribution interarrival;
  core::DiscreteDistribution nurse_service_middle_age;
  core::DiscreteDistribution nurse_service_elderly;
  core::DiscreteDistribution exam_middle_age;
  core::DiscreteDistribution exam_elderly;
  double middle_age_probability = 0.7;
  double balk_probability = 0.2;
  double balk_wait_threshold = 20.0;
  int num_doctors = 2;
};

// Builds the clinic tables. With ProbabilitySource::kSpecification the tables
// are those of the project description. With kRandom every table keeps its
// number of outcomes but gets new random outcomes (distinct integer minutes)
// and random probabilities, drawn from a generator seeded with `seed`.
ClinicConfig MakeClinicConfig(core::ProbabilitySource source, uint64_t seed);

}  // namespace clinic

#endif  // MODSIM_CLINIC_CLINIC_CONFIG_H_
