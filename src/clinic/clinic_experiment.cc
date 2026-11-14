#include "clinic/clinic_experiment.h"

#include <cstddef>
#include <utility>

#include "clinic/clinic_simulation.h"

namespace clinic {

namespace {

// Replications with no observation (e.g. no elderly patient was examined)
// are skipped rather than counted as zero.
void AddMean(const core::WelfordSum& run, core::WelfordSum& aggregate) {
  if (run.count() > 0) {
    aggregate.Add(run.mean());
  }
}

}  // namespace

ClinicExperiment::ClinicExperiment(ClinicConfig config, uint64_t base_seed)
    : config_(std::move(config)), base_seed_(base_seed) {}

ClinicAggregate ClinicExperiment::Run(int replications,
                                      double run_length) const {
  ClinicAggregate aggregate;
  aggregate.idle_doctor.resize(static_cast<std::size_t>(config_.num_doctors));

  for (int r = 0; r < replications; ++r) {
    ClinicSimulation simulation(config_, base_seed_ + static_cast<uint64_t>(r));
    simulation.Start();
    simulation.Run(run_length);
    const ClinicStats& stats = simulation.stats();

    aggregate.interarrival.Merge(stats.interarrival);
    aggregate.nurse_service_middle_age.Merge(stats.nurse_service_middle_age);
    aggregate.nurse_service_elderly.Merge(stats.nurse_service_elderly);
    aggregate.exam_time_middle_age.Merge(stats.exam_time_middle_age);
    aggregate.exam_time_elderly.Merge(stats.exam_time_elderly);

    AddMean(stats.wait_nurse_middle_age, aggregate.wait_nurse_middle_age);
    AddMean(stats.wait_nurse_elderly, aggregate.wait_nurse_elderly);
    AddMean(stats.wait_doctor_middle_age, aggregate.wait_doctor_middle_age);
    AddMean(stats.wait_doctor_elderly, aggregate.wait_doctor_elderly);
    AddMean(stats.wait_total_middle_age, aggregate.wait_total_middle_age);
    AddMean(stats.wait_total_elderly, aggregate.wait_total_elderly);
    AddMean(stats.wait_total_all, aggregate.wait_total_all);
    if (stats.wait_total_all.count() > 0) {
      aggregate.run_wait_total_all.push_back(stats.wait_total_all.mean());
    }

    aggregate.max_queue_nurse.Add(stats.nurse_queue.max_length);
    aggregate.max_queue_doctor_a.Add(stats.doctor_a_queue.max_length);
    aggregate.max_queue_doctor_b.Add(stats.doctor_b_queue.max_length);

    aggregate.probability_wait_nurse.Add(
        stats.nurse_queue.ProbabilityOfWaiting());
    aggregate.probability_wait_doctor_a.Add(
        stats.doctor_a_queue.ProbabilityOfWaiting());
    aggregate.probability_wait_doctor_b.Add(
        stats.doctor_b_queue.ProbabilityOfWaiting());

    aggregate.idle_nurse.Add(stats.nurse_idle.GetAverage(run_length));
    for (std::size_t d = 0; d < stats.doctor_idle.size(); ++d) {
      aggregate.idle_doctor[d].Add(stats.doctor_idle[d].GetAverage(run_length));
    }

    aggregate.balked_count.Add(stats.balked_count);
    aggregate.total_patients.Add(stats.total_patients);
  }
  return aggregate;
}

}  // namespace clinic
