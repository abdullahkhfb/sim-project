// Console report for Problem 1, the medical clinic.

#ifndef MODSIM_CLI_CLINIC_REPORT_H_
#define MODSIM_CLI_CLINIC_REPORT_H_

#include <ostream>

#include "core/discrete_distribution.h"

namespace cli {

// Runs the clinic experiment with the given probability source and prints the
// answers to the eight questions of the project description.
void PrintClinicReport(std::ostream& out, core::ProbabilitySource source);

}  // namespace cli

#endif  // MODSIM_CLI_CLINIC_REPORT_H_
