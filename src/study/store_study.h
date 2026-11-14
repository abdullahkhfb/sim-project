// A complete study of Problem 2, the electric appliance store.

#ifndef MODSIM_STUDY_STORE_STUDY_H_
#define MODSIM_STUDY_STORE_STUDY_H_

#include <cstdint>
#include <utility>
#include <vector>

#include "store/store_config.h"
#include "store/store_experiment.h"
#include "study/measures.h"

namespace study {

// `config.policy` is the baseline policy. The review-period sweep keeps its
// order-up-to levels and tries N = 1 .. `max_review_period`. The level grid
// keeps its review period and tries every pair from `order_levels_a` and
// `order_levels_b`.
struct StoreStudySettings {
  explicit StoreStudySettings(store::StoreConfig store_config);

  store::StoreConfig config;
  uint64_t base_seed = 100;
  int replications = 100;
  int sweep_replications = 50;
  int run_days = 365;
  int max_review_period = 10;
  std::vector<int> order_levels_a;
  std::vector<int> order_levels_b;
};

struct StoreStudy {
  StoreStudySettings settings;
  store::StoreAggregate baseline;
  std::vector<store::SweepPoint> review_period_points;
  // Row-major: one row per entry of order_levels_a, one column per entry of
  // order_levels_b.
  std::vector<store::SweepPoint> order_level_points;
  store::SweepPoint baseline_point;
};

StoreStudy RunStoreStudy(const StoreStudySettings& settings,
                         const ProgressCallback& progress);

// Orders by profit; equal profit favours the policy that stocks less.
bool MoreProfitable(const store::SweepPoint& lhs, const store::SweepPoint& rhs);

// Returns the most profitable point. `points` must not be empty.
const store::SweepPoint& BestPoint(
    const std::vector<store::SweepPoint>& points);

// Questions 1 and 2 of the project description.
std::vector<Measure> StoreMeasures(const StoreStudy& study);

// Questions 3 and 4.
std::vector<TheoryRow> StoreTheoryRows(const StoreStudy& study);

}  // namespace study

#endif  // MODSIM_STUDY_STORE_STUDY_H_
