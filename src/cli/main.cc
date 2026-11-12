// Headless runner: prints the results of both problems, once with the
// probabilities of the project description and once with random ones.

#include <iostream>

#include "cli/clinic_report.h"
#include "cli/store_report.h"
#include "core/discrete_distribution.h"

int main() {
  for (core::ProbabilitySource source :
       {core::ProbabilitySource::kSpecification,
        core::ProbabilitySource::kRandom}) {
    cli::PrintClinicReport(std::cout, source);
    cli::PrintStoreReport(std::cout, source);
  }
  return 0;
}
