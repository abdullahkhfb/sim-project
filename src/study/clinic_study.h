// A complete study of Problem 1, the medical clinic.

#ifndef MODSIM_STUDY_CLINIC_STUDY_H_
#define MODSIM_STUDY_CLINIC_STUDY_H_

#include <cstdint>
#include <utility>
#include <vector>

#include "clinic/clinic_config.h"
#include "clinic/clinic_experiment.h"
#include "study/measures.h"

namespace study {

struct ClinicStudySettings {
  explicit ClinicStudySettings(clinic::ClinicConfig clinic_config)
      : config(std::move(clinic_config)) {}

  clinic::ClinicConfig config;
  uint64_t base_seed = 100;
  int replications = 500;
  double run_length = 480.0;
};

struct ClinicStudy {
  ClinicStudySettings settings;
  clinic::ClinicAggregate two_doctors;
  clinic::ClinicAggregate three_doctors;
};

// Runs the experiment with two doctors and again with three.
ClinicStudy RunClinicStudy(const ClinicStudySettings& settings,
                           const ProgressCallback& progress);

// Questions 1 to 5 of the project description.
std::vector<Measure> ClinicMeasures(const ClinicStudy& study);

// Questions 6 and 7.
std::vector<TheoryRow> ClinicTheoryRows(const ClinicStudy& study);

// Question 8: waiting times with two doctors (before) and three (after).
std::vector<Comparison> ClinicDoctorComparison(const ClinicStudy& study);

}  // namespace study

#endif  // MODSIM_STUDY_CLINIC_STUDY_H_
