// src/cli/main.cc

#include <iomanip>
#include <iostream>

#include "clinic/clinic_config.h"
#include "clinic/clinic_experiment.h"

namespace
{

  /// @brief Prints a metric with its mean and 95% confidence interval.
  /// @param name The name of the metric.
  /// @param sum The aggregated WelfordSum containing the data.
  void PrintMetric(const char *name, const core::WelfordSum &sum)
  {
    std::cout << std::left << std::setw(24) << name << " | "
              << std::right << std::setw(8) << std::fixed << std::setprecision(2)
              << sum.mean() << " ± " << sum.ConfidenceInterval95() << "\n";
  }

} // namespace

/// @brief Entry point for the headless CLI runner.
int main()
{
  std::cout << "=== Clinic Simulation: 30 Replications ===\n";
  std::cout << "Run Length: 480 minutes (8 hours)\n";
  std::cout << "Mode: Exact PDF Tables\n\n";

  // 1. Create the configuration using PDF tables (randomize = false).
  clinic::ClinicConfig config = clinic::MakeDefaultConfig(42, false);

  // 2. Create the experiment runner with base seed 100.
  clinic::ClinicExperiment experiment(config, 100);

  // 3. Run 30 replications of 8-hour (480 min) shifts.
  clinic::ClinicAggregate agg = experiment.Run(30, 480.0);

  // 4. Print the aggregated results.
  std::cout << "Metric                   |  Mean ± 95% CI\n";
  std::cout << "-------------------------|------------------\n";

  PrintMetric("Total Patients", agg.total_patients);
  PrintMetric("Balked Patients", agg.balked_count);
  std::cout << "\n";

  PrintMetric("Exam Middle-Age", agg.exam_middle);
  PrintMetric("Exam Elderly", agg.exam_elderly);
  std::cout << "\n";

  PrintMetric("Wait Nurse Middle", agg.wait_nurse_middle);
  PrintMetric("Wait Nurse Elderly", agg.wait_nurse_elderly);
  PrintMetric("Wait Doctor Middle", agg.wait_doctor_middle);
  PrintMetric("Wait Doctor Elderly", agg.wait_doctor_elderly);
  std::cout << "\n";

  PrintMetric("Max Q Nurse", agg.max_queue_nurse);
  PrintMetric("Max Q Doc A", agg.max_queue_doctor_a);
  PrintMetric("Max Q Doc B", agg.max_queue_doctor_b);
  std::cout << "\n";

  PrintMetric("Idle Nurse (%)", agg.idle_nurse);
  PrintMetric("Idle Doc A (%)", agg.idle_doctor_a);
  PrintMetric("Idle Doc B (%)", agg.idle_doctor_b);

  return 0;
}