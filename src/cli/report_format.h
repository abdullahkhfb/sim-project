// Formatting helpers shared by the CLI reports.

#ifndef MODSIM_CLI_REPORT_FORMAT_H_
#define MODSIM_CLI_REPORT_FORMAT_H_

#include <iomanip>
#include <ostream>
#include <string>

#include "core/discrete_distribution.h"
#include "core/statistics.h"

namespace cli {

inline const char* SourceName(core::ProbabilitySource source) {
  return source == core::ProbabilitySource::kSpecification
             ? "project specification"
             : "random probabilities";
}

inline void PrintHeading(std::ostream& out, const std::string& title) {
  out << "\n"
      << std::string(72, '=') << "\n"
      << title << "\n"
      << std::string(72, '=') << "\n";
}

// Writes "label: value (probability), ..." for the table.
inline void PrintTable(std::ostream& out, const std::string& label,
                       const core::DiscreteDistribution& table) {
  out << "  " << label << ":";
  for (std::size_t i = 0; i < table.values().size(); ++i) {
    out << (i == 0 ? " " : ", ") << std::defaultfloat << table.values()[i]
        << " (" << std::fixed << std::setprecision(2)
        << table.probabilities()[i] << ")";
  }
  out << "\n";
}

// Writes "label  mean +/- half-width".
inline void PrintMeasure(std::ostream& out, const std::string& label,
                         const core::WelfordSum& measure, double scale = 1.0) {
  out << "  " << std::left << std::setw(34) << label << std::right << std::fixed
      << std::setprecision(3) << std::setw(9) << measure.mean() * scale
      << " +/- " << measure.ConfidenceInterval95() * scale << "\n";
}

}  // namespace cli

#endif  // MODSIM_CLI_REPORT_FORMAT_H_
