// Comparison of experimental means with their theoretical values.

#ifndef MODSIM_CORE_THEORY_CHECK_H_
#define MODSIM_CORE_THEORY_CHECK_H_

#include <ostream>
#include <string>

#include "core/statistics.h"

namespace core {

// Returns true if `theoretical` lies inside the 95% confidence interval of the
// experimental mean.
bool MatchesTheory(double theoretical, const WelfordSum& experimental);

// Writes one line comparing `theoretical` with the experimental mean.
void PrintTheoryCheck(std::ostream& out, const std::string& name,
                      double theoretical, const WelfordSum& experimental);

}  // namespace core

#endif  // MODSIM_CORE_THEORY_CHECK_H_
