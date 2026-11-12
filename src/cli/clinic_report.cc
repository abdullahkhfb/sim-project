#include "cli/clinic_report.h"

#include <cstdint>
#include <iomanip>
#include <string>

#include "cli/report_format.h"
#include "clinic/clinic_config.h"
#include "clinic/clinic_experiment.h"
#include "core/theory_check.h"

namespace cli {

namespace {

constexpr uint64_t kProbabilitySeed = 2026;
constexpr uint64_t kBaseSeed = 100;
constexpr int kReplications = 500;
constexpr double kRunLengthMinutes = 480.0;

void PrintTables(std::ostream& out, const clinic::ClinicConfig& config) {
  PrintTable(out, "Time between arrivals (min)", config.interarrival);
  PrintTable(out, "Middle-age examination (min)", config.exam_middle_age);
  PrintTable(out, "Elderly examination (min)", config.exam_elderly);
}

void PrintExaminationAndWaits(std::ostream& out,
                              const clinic::ClinicAggregate& a) {
  out << "\n1. Average examination time (min)\n";
  PrintMeasure(out, "middle-age patients", a.exam_time_middle_age);
  PrintMeasure(out, "elderly patients", a.exam_time_elderly);

  out << "\n2. Average waiting time (min)\n";
  PrintMeasure(out, "nurse queue, middle-age", a.wait_nurse_middle_age);
  PrintMeasure(out, "nurse queue, elderly", a.wait_nurse_elderly);
  PrintMeasure(out, "doctor queue, middle-age", a.wait_doctor_middle_age);
  PrintMeasure(out, "doctor queue, elderly", a.wait_doctor_elderly);
  PrintMeasure(out, "all queues, middle-age patients", a.wait_total_middle_age);
  PrintMeasure(out, "all queues, elderly patients", a.wait_total_elderly);
  PrintMeasure(out, "all queues, all patients", a.wait_total_all);
}

void PrintQueuesAndIdleTime(std::ostream& out,
                            const clinic::ClinicAggregate& a) {
  out << "\n3. Maximum queue length (patients)\n";
  PrintMeasure(out, "nurse", a.max_queue_nurse);
  PrintMeasure(out, "doctor A (middle-age)", a.max_queue_doctor_a);
  PrintMeasure(out, "doctor B (elderly)", a.max_queue_doctor_b);

  out << "\n4. Probability that a patient waits (%)\n";
  PrintMeasure(out, "nurse queue", a.probability_wait_nurse, 100.0);
  PrintMeasure(out, "doctor A queue", a.probability_wait_doctor_a, 100.0);
  PrintMeasure(out, "doctor B queue", a.probability_wait_doctor_b, 100.0);

  out << "\n5. Portion of idle time (%)\n";
  PrintMeasure(out, "nurse", a.idle_nurse, 100.0);
  PrintMeasure(out, "doctor A", a.idle_doctor[0], 100.0);
  PrintMeasure(out, "doctor B", a.idle_doctor[1], 100.0);
  PrintMeasure(out, "patients who balked per run", a.balked_count);
}

void PrintTheoryChecks(std::ostream& out, const clinic::ClinicConfig& config,
                       const clinic::ClinicAggregate& a) {
  out << "\n6. Theoretical vs experimental service times (min)\n";
  core::PrintTheoryCheck(out, "  exam, middle-age",
                         config.exam_middle_age.theoretical_mean(),
                         a.exam_time_middle_age);
  core::PrintTheoryCheck(out, "  exam, elderly",
                         config.exam_elderly.theoretical_mean(),
                         a.exam_time_elderly);
  core::PrintTheoryCheck(out, "  nurse, middle-age",
                         config.nurse_service_middle_age.theoretical_mean(),
                         a.nurse_service_middle_age);
  core::PrintTheoryCheck(out, "  nurse, elderly",
                         config.nurse_service_elderly.theoretical_mean(),
                         a.nurse_service_elderly);

  out << "\n7. Theoretical vs experimental inter-arrival time (min)\n";
  core::PrintTheoryCheck(out, "  time between arrivals",
                         config.interarrival.theoretical_mean(),
                         a.interarrival);
}

void PrintComparison(std::ostream& out, const std::string& label, double before,
                     double after) {
  out << "  " << std::left << std::setw(34) << label << std::right << std::fixed
      << std::setprecision(3) << std::setw(9) << before << std::setw(10)
      << after << std::setw(10) << after - before << "\n";
}

void PrintExtraDoctor(std::ostream& out, const clinic::ClinicAggregate& two,
                      const clinic::ClinicAggregate& three) {
  out << "\n8. Effect of a third doctor on waiting time (min)\n"
      << "  " << std::left << std::setw(34) << "" << std::right << std::setw(9)
      << "2 doctors" << std::setw(10) << "3 doctors" << std::setw(10)
      << "change" << "\n";
  PrintComparison(out, "doctor queue, middle-age",
                  two.wait_doctor_middle_age.mean(),
                  three.wait_doctor_middle_age.mean());
  PrintComparison(out, "doctor queue, elderly", two.wait_doctor_elderly.mean(),
                  three.wait_doctor_elderly.mean());
  PrintComparison(out, "all queues, middle-age patients",
                  two.wait_total_middle_age.mean(),
                  three.wait_total_middle_age.mean());
  PrintComparison(out, "all queues, elderly patients",
                  two.wait_total_elderly.mean(),
                  three.wait_total_elderly.mean());
  PrintComparison(out, "all queues, all patients", two.wait_total_all.mean(),
                  three.wait_total_all.mean());
}

}  // namespace

void PrintClinicReport(std::ostream& out, core::ProbabilitySource source) {
  clinic::ClinicConfig config =
      clinic::MakeClinicConfig(source, kProbabilitySeed);
  PrintHeading(out, std::string("Problem 1: Medical Clinic (") +
                        SourceName(source) + ")");
  PrintTables(out, config);
  out << "  " << kReplications << " replications of "
      << static_cast<int>(kRunLengthMinutes)
      << " minutes, mean +/- 95% confidence interval\n";

  const clinic::ClinicAggregate two =
      clinic::ClinicExperiment(config, kBaseSeed)
          .Run(kReplications, kRunLengthMinutes);
  PrintExaminationAndWaits(out, two);
  PrintQueuesAndIdleTime(out, two);
  PrintTheoryChecks(out, config, two);

  config.num_doctors = 3;
  const clinic::ClinicAggregate three =
      clinic::ClinicExperiment(config, kBaseSeed)
          .Run(kReplications, kRunLengthMinutes);
  PrintExtraDoctor(out, two, three);
}

}  // namespace cli
