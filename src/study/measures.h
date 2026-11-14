// Named result rows shared by the GUI tables and the CSV export.

#ifndef MODSIM_STUDY_MEASURES_H_
#define MODSIM_STUDY_MEASURES_H_

#include <functional>
#include <string>

#include "core/statistics.h"

namespace study {

// Receives a value in [0, 1] as a long computation advances.
using ProgressCallback = std::function<void(double fraction)>;

// One estimated quantity. Display `value.mean() * scale`, for example to show
// a fraction as a percentage.
struct Measure {
  std::string section;
  std::string name;
  core::WelfordSum value;
  double scale = 1.0;
};

// An experimental mean compared with its theoretical value.
struct TheoryRow {
  std::string name;
  double theoretical = 0.0;
  core::WelfordSum experimental;
};

// Two estimates of the same quantity under different conditions.
struct Comparison {
  std::string name;
  double before = 0.0;
  double after = 0.0;
};

}  // namespace study

#endif  // MODSIM_STUDY_MEASURES_H_
