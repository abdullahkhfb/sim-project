// Independent replications of the clinic simulation.

#ifndef MODSIM_CLINIC_CLINIC_EXPERIMENT_H_
#define MODSIM_CLINIC_CLINIC_EXPERIMENT_H_

#include <cstdint>
#include <vector>

#include "clinic/clinic_config.h"
#include "core/statistics.h"

namespace clinic {

// The sampled times (inter-arrival, nurse and examination) pool every sample
// of every replication, so their means estimate the theoretical means without
// the bias that averaging per-run means of time-truncated runs would have.
// Every other WelfordSum holds one observation per replication: that
// replication's mean, maximum or fraction.
struct ClinicAggregate {
  core::WelfordSum interarrival;
  core::WelfordSum nurse_service_middle_age;
  core::WelfordSum nurse_service_elderly;
  core::WelfordSum exam_time_middle_age;
  core::WelfordSum exam_time_elderly;

  core::WelfordSum wait_nurse_middle_age;
  core::WelfordSum wait_nurse_elderly;
  core::WelfordSum wait_doctor_middle_age;
  core::WelfordSum wait_doctor_elderly;
  core::WelfordSum wait_total_middle_age;
  core::WelfordSum wait_total_elderly;
  core::WelfordSum wait_total_all;

  core::WelfordSum max_queue_nurse;
  core::WelfordSum max_queue_doctor_a;
  core::WelfordSum max_queue_doctor_b;

  core::WelfordSum probability_wait_nurse;
  core::WelfordSum probability_wait_doctor_a;
  core::WelfordSum probability_wait_doctor_b;

  // Fractions of the run length, in [0, 1].
  core::WelfordSum idle_nurse;
  std::vector<core::WelfordSum> idle_doctor;  // Indexed from doctor A.

  core::WelfordSum balked_count;
  core::WelfordSum total_patients;

  // The mean total waiting time of all patients in each replication that
  // examined at least one patient, in replication order.
  std::vector<double> run_wait_total_all;
};

class ClinicExperiment {
 public:
  ClinicExperiment(ClinicConfig config, uint64_t base_seed);

  // Runs `replications` simulations of `run_length` minutes, replication r
  // seeded with base_seed + r, and aggregates their statistics.
  ClinicAggregate Run(int replications, double run_length) const;

 private:
  ClinicConfig config_;
  uint64_t base_seed_;
};

}  // namespace clinic

#endif  // MODSIM_CLINIC_CLINIC_EXPERIMENT_H_
