#include "study/store_study.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "core/check.h"

namespace study {

StoreStudySettings::StoreStudySettings(store::StoreConfig store_config)
    : config(std::move(store_config)) {
  for (int a = 40; a <= 300; a += 20) {
    order_levels_a.push_back(a);
  }
  for (int b = 10; b <= 70; b += 10) {
    order_levels_b.push_back(b);
  }
}

bool MoreProfitable(const store::SweepPoint& lhs,
                    const store::SweepPoint& rhs) {
  if (lhs.mean_profit != rhs.mean_profit) {
    return lhs.mean_profit > rhs.mean_profit;
  }
  return lhs.policy.order_up_to_a + 4 * lhs.policy.order_up_to_b <
         rhs.policy.order_up_to_a + 4 * rhs.policy.order_up_to_b;
}

const store::SweepPoint& BestPoint(
    const std::vector<store::SweepPoint>& points) {
  if (points.empty()) {
    core::Die("BestPoint requires at least one point");
  }
  return *std::min_element(points.begin(), points.end(), MoreProfitable);
}

StoreStudy RunStoreStudy(const StoreStudySettings& settings,
                         const ProgressCallback& progress) {
  const store::StoreExperiment experiment(settings.config, settings.base_seed);
  const store::StorePolicy& baseline = settings.config.policy;
  const double steps = 1.0 + settings.max_review_period +
                       static_cast<double>(settings.order_levels_a.size());
  double done = 0.0;
  auto advance = [&]() {
    done += 1.0;
    if (progress) {
      progress(done / steps);
    }
  };
  if (progress) {
    progress(0.0);
  }

  StoreStudy result{settings, {}, {}, {}, {baseline, 0.0, 0.0}};
  result.baseline =
      experiment.Run(baseline, settings.replications, settings.run_days);
  advance();

  for (int n = 1; n <= settings.max_review_period; ++n) {
    std::vector<store::SweepPoint> row = experiment.RunSweep(
        {n}, {baseline.order_up_to_a}, {baseline.order_up_to_b},
        settings.sweep_replications, settings.run_days);
    result.review_period_points.insert(result.review_period_points.end(),
                                       row.begin(), row.end());
    advance();
  }

  for (int a : settings.order_levels_a) {
    std::vector<store::SweepPoint> row = experiment.RunSweep(
        {baseline.review_period_n}, {a}, settings.order_levels_b,
        settings.sweep_replications, settings.run_days);
    result.order_level_points.insert(result.order_level_points.end(),
                                     row.begin(), row.end());
    advance();
  }

  const store::StoreAggregate base =
      experiment.Run(baseline, settings.sweep_replications, settings.run_days);
  result.baseline_point = {baseline, base.profit.mean(),
                           base.profit.ConfidenceInterval95()};
  return result;
}

std::vector<Measure> StoreMeasures(const StoreStudy& study) {
  const store::StoreAggregate& a = study.baseline;
  const std::string inventory = "1. Average ending inventory (units)";
  const std::string profit = "2. Average net profit of the store (LE)";
  const double days = study.settings.run_days;
  return {
      {inventory, "product A", a.ending_inventory_a, 1.0},
      {inventory, "product B", a.ending_inventory_b, 1.0},
      {profit, "per " + std::to_string(study.settings.run_days) + " days",
       a.profit, 1.0},
      {profit, "per day", a.profit, 1.0 / days},
      {profit, "lost sales A per run (units)", a.lost_sales_a, 1.0},
      {profit, "lost sales B per run (units)", a.lost_sales_b, 1.0},
  };
}

std::vector<TheoryRow> StoreTheoryRows(const StoreStudy& study) {
  const store::StoreConfig& c = study.settings.config;
  const store::StoreAggregate& a = study.baseline;
  return {
      {"3. daily demand, product A (units)", c.demand_a.theoretical_mean(),
       a.demand_a},
      {"3. daily demand, product B (units)", c.demand_b.theoretical_mean(),
       a.demand_b},
      {"4. lead time (days)", c.lead_time.theoretical_mean(), a.lead_time},
  };
}

}  // namespace study
