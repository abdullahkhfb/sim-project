#include "study/clinic_study.h"

#include <string>
#include <utility>
#include <vector>

namespace study {

ClinicStudy RunClinicStudy(const ClinicStudySettings& settings,
                           const ProgressCallback& progress) {
  clinic::ClinicConfig config = settings.config;
  config.num_doctors = 2;
  if (progress) {
    progress(0.0);
  }
  clinic::ClinicAggregate two =
      clinic::ClinicExperiment(config, settings.base_seed)
          .Run(settings.replications, settings.run_length);
  if (progress) {
    progress(0.5);
  }
  config.num_doctors = 3;
  clinic::ClinicAggregate three =
      clinic::ClinicExperiment(config, settings.base_seed)
          .Run(settings.replications, settings.run_length);
  if (progress) {
    progress(1.0);
  }
  return ClinicStudy{settings, std::move(two), std::move(three)};
}

std::vector<Measure> ClinicMeasures(const ClinicStudy& study) {
  const clinic::ClinicAggregate& a = study.two_doctors;
  const std::string exam = "1. Average examination time (min)";
  const std::string wait = "2. Average waiting time (min)";
  const std::string queue = "3. Maximum queue length (patients)";
  const std::string probability = "4. Probability that a patient waits (%)";
  const std::string idle = "5. Portion of idle time (%)";
  return {
      {exam, "middle-age patients", a.exam_time_middle_age, 1.0},
      {exam, "elderly patients", a.exam_time_elderly, 1.0},
      {wait, "nurse queue, middle-age", a.wait_nurse_middle_age, 1.0},
      {wait, "nurse queue, elderly", a.wait_nurse_elderly, 1.0},
      {wait, "doctor queue, middle-age", a.wait_doctor_middle_age, 1.0},
      {wait, "doctor queue, elderly", a.wait_doctor_elderly, 1.0},
      {wait, "all queues, middle-age patients", a.wait_total_middle_age, 1.0},
      {wait, "all queues, elderly patients", a.wait_total_elderly, 1.0},
      {wait, "all queues, all patients", a.wait_total_all, 1.0},
      {queue, "nurse", a.max_queue_nurse, 1.0},
      {queue, "doctor A (middle-age)", a.max_queue_doctor_a, 1.0},
      {queue, "doctor B (elderly)", a.max_queue_doctor_b, 1.0},
      {probability, "nurse queue", a.probability_wait_nurse, 100.0},
      {probability, "doctor A queue", a.probability_wait_doctor_a, 100.0},
      {probability, "doctor B queue", a.probability_wait_doctor_b, 100.0},
      {idle, "nurse", a.idle_nurse, 100.0},
      {idle, "doctor A", a.idle_doctor[0], 100.0},
      {idle, "doctor B", a.idle_doctor[1], 100.0},
      {idle, "patients who balked per run", a.balked_count, 1.0},
  };
}

std::vector<TheoryRow> ClinicTheoryRows(const ClinicStudy& study) {
  const clinic::ClinicConfig& c = study.settings.config;
  const clinic::ClinicAggregate& a = study.two_doctors;
  return {
      {"6. exam, middle-age (min)", c.exam_middle_age.theoretical_mean(),
       a.exam_time_middle_age},
      {"6. exam, elderly (min)", c.exam_elderly.theoretical_mean(),
       a.exam_time_elderly},
      {"6. nurse, middle-age (min)",
       c.nurse_service_middle_age.theoretical_mean(),
       a.nurse_service_middle_age},
      {"6. nurse, elderly (min)", c.nurse_service_elderly.theoretical_mean(),
       a.nurse_service_elderly},
      {"7. time between arrivals (min)", c.interarrival.theoretical_mean(),
       a.interarrival},
  };
}

std::vector<Comparison> ClinicDoctorComparison(const ClinicStudy& study) {
  const clinic::ClinicAggregate& two = study.two_doctors;
  const clinic::ClinicAggregate& three = study.three_doctors;
  return {
      {"doctor queue, middle-age", two.wait_doctor_middle_age.mean(),
       three.wait_doctor_middle_age.mean()},
      {"doctor queue, elderly", two.wait_doctor_elderly.mean(),
       three.wait_doctor_elderly.mean()},
      {"all queues, middle-age patients", two.wait_total_middle_age.mean(),
       three.wait_total_middle_age.mean()},
      {"all queues, elderly patients", two.wait_total_elderly.mean(),
       three.wait_total_elderly.mean()},
      {"all queues, all patients", two.wait_total_all.mean(),
       three.wait_total_all.mean()},
  };
}

}  // namespace study
