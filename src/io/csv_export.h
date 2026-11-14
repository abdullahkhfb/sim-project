// CSV export of the study results.

#ifndef MODSIM_IO_CSV_EXPORT_H_
#define MODSIM_IO_CSV_EXPORT_H_

#include <ostream>
#include <string>

#include "study/clinic_study.h"
#include "study/store_study.h"

namespace io {

// Writes the measures, theory checks and doctor comparison, one per row, with
// the header section,name,mean,ci95_half_width,theoretical,matches_theory.
void WriteClinicCsv(std::ostream& out, const study::ClinicStudy& study);

// Writes the measures and theory checks in the same layout.
void WriteStoreCsv(std::ostream& out, const study::StoreStudy& study);

// Writes one row per policy of the review-period sweep and of the order-level
// grid with the header sweep,review_period,order_up_to_a,order_up_to_b,
// mean_profit,ci95_half_width.
void WriteStoreSweepCsv(std::ostream& out, const study::StoreStudy& study);

// Each Save function returns false if a file could not be written. The store
// study writes `path` and a second file whose name is `path` with
// "_sweeps" inserted before the extension.
bool SaveClinicCsv(const std::string& path, const study::ClinicStudy& study);
bool SaveStoreCsv(const std::string& path, const study::StoreStudy& study);

// Returns `path` with `suffix` inserted before its extension.
std::string InsertBeforeExtension(const std::string& path,
                                  const std::string& suffix);

}  // namespace io

#endif  // MODSIM_IO_CSV_EXPORT_H_
