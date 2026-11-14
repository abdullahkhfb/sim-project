#include "io/csv_export.h"

#include <fstream>
#include <functional>
#include <string>
#include <vector>

#include "core/theory_check.h"

namespace io {

namespace {

constexpr int kPrecision = 6;

std::string Quote(const std::string& text) {
  std::string quoted = "\"";
  for (char c : text) {
    if (c == '"') {
      quoted += '"';
    }
    quoted += c;
  }
  return quoted + "\"";
}

void WriteHeader(std::ostream& out) {
  out << "section,name,mean,ci95_half_width,theoretical,matches_theory\n";
}

void WriteMeasures(std::ostream& out,
                   const std::vector<study::Measure>& measures) {
  for (const study::Measure& m : measures) {
    out << Quote(m.section) << ',' << Quote(m.name) << ','
        << m.value.mean() * m.scale << ','
        << m.value.ConfidenceInterval95() * m.scale << ",,\n";
  }
}

void WriteTheoryRows(std::ostream& out,
                     const std::vector<study::TheoryRow>& rows) {
  for (const study::TheoryRow& row : rows) {
    out << "\"theory check\"," << Quote(row.name) << ','
        << row.experimental.mean() << ','
        << row.experimental.ConfidenceInterval95() << ',' << row.theoretical
        << ','
        << (core::MatchesTheory(row.theoretical, row.experimental) ? "yes"
                                                                   : "no")
        << '\n';
  }
}

bool Save(const std::string& path,
          const std::function<void(std::ostream&)>& write) {
  std::ofstream file(path);
  if (!file) {
    return false;
  }
  write(file);
  file.flush();
  return static_cast<bool>(file);
}

}  // namespace

void WriteClinicCsv(std::ostream& out, const study::ClinicStudy& study) {
  out.precision(kPrecision);
  WriteHeader(out);
  WriteMeasures(out, study::ClinicMeasures(study));
  WriteTheoryRows(out, study::ClinicTheoryRows(study));
  const std::string section = Quote("8. two vs three doctors (min)");
  for (const study::Comparison& c : study::ClinicDoctorComparison(study)) {
    out << section << ',' << Quote(c.name + " (2 doctors)") << ',' << c.before
        << ",,,\n"
        << section << ',' << Quote(c.name + " (3 doctors)") << ',' << c.after
        << ",,,\n";
  }
}

void WriteStoreCsv(std::ostream& out, const study::StoreStudy& study) {
  out.precision(kPrecision);
  WriteHeader(out);
  WriteMeasures(out, study::StoreMeasures(study));
  WriteTheoryRows(out, study::StoreTheoryRows(study));
}

void WriteStoreSweepCsv(std::ostream& out, const study::StoreStudy& study) {
  out.precision(kPrecision);
  out << "sweep,review_period,order_up_to_a,order_up_to_b,mean_profit,"
         "ci95_half_width\n";
  auto write = [&out](const char* sweep,
                      const std::vector<store::SweepPoint>& points) {
    for (const store::SweepPoint& p : points) {
      out << sweep << ',' << p.policy.review_period_n << ','
          << p.policy.order_up_to_a << ',' << p.policy.order_up_to_b << ','
          << p.mean_profit << ',' << p.ci95_profit << '\n';
    }
  };
  write("review_period", study.review_period_points);
  write("order_levels", study.order_level_points);
}

std::string InsertBeforeExtension(const std::string& path,
                                  const std::string& suffix) {
  const std::size_t slash = path.find_last_of("/\\");
  const std::size_t dot = path.find_last_of('.');
  if (dot == std::string::npos || (slash != std::string::npos && dot < slash)) {
    return path + suffix;
  }
  return path.substr(0, dot) + suffix + path.substr(dot);
}

bool SaveClinicCsv(const std::string& path, const study::ClinicStudy& study) {
  return Save(path, [&](std::ostream& out) { WriteClinicCsv(out, study); });
}

bool SaveStoreCsv(const std::string& path, const study::StoreStudy& study) {
  const bool summary =
      Save(path, [&](std::ostream& out) { WriteStoreCsv(out, study); });
  const bool sweeps =
      Save(InsertBeforeExtension(path, "_sweeps"),
           [&](std::ostream& out) { WriteStoreSweepCsv(out, study); });
  return summary && sweeps;
}

}  // namespace io
