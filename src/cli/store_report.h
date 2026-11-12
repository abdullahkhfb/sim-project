// Console report for Problem 2, the electric appliance store.

#ifndef MODSIM_CLI_STORE_REPORT_H_
#define MODSIM_CLI_STORE_REPORT_H_

#include <ostream>

#include "core/discrete_distribution.h"

namespace cli {

// Runs the store experiments with the given probability source and prints the
// answers to the six questions of the project description.
void PrintStoreReport(std::ostream& out, core::ProbabilitySource source);

}  // namespace cli

#endif  // MODSIM_CLI_STORE_REPORT_H_
