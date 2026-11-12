#include "core/theory_check.h"

#include <cmath>
#include <iomanip>
#include <string>

namespace core {

bool MatchesTheory(double theoretical, const WelfordSum& experimental) {
  return std::abs(experimental.mean() - theoretical) <=
         experimental.ConfidenceInterval95();
}

void PrintTheoryCheck(std::ostream& out, const std::string& name,
                      double theoretical, const WelfordSum& experimental) {
  out << std::left << std::setw(28) << name << std::right << std::fixed
      << std::setprecision(3) << " theoretical " << std::setw(7) << theoretical
      << "  experimental " << std::setw(7) << experimental.mean() << " +/- "
      << experimental.ConfidenceInterval95() << "  "
      << (MatchesTheory(theoretical, experimental) ? "match" : "NO MATCH")
      << "\n";
}

}  // namespace core
