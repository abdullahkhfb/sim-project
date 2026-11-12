#include "cli/store_report.h"

#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <string>
#include <vector>

#include "cli/report_format.h"
#include "core/theory_check.h"
#include "store/store_config.h"
#include "store/store_experiment.h"

namespace cli {

namespace {

constexpr uint64_t kProbabilitySeed = 2026;
constexpr uint64_t kBaseSeed = 100;
constexpr int kReplications = 100;
constexpr int kSweepReplications = 50;
constexpr int kRunDays = 365;
constexpr int kTopPolicies = 5;

void PrintPolicy(std::ostream& out, const store::StorePolicy& policy) {
  out << "N = " << std::setw(2) << policy.review_period_n
      << ", mA = " << std::setw(3) << policy.order_up_to_a
      << ", mB = " << std::setw(3) << policy.order_up_to_b;
}

void PrintSweepPoint(std::ostream& out, const store::SweepPoint& point) {
  out << "  ";
  PrintPolicy(out, point.policy);
  out << "  profit " << std::fixed << std::setprecision(0) << std::setw(8)
      << point.mean_profit << " +/- " << point.ci95_profit << "\n";
}

// Orders by profit; equal profit favours the policy that stocks less.
bool MoreProfitable(const store::SweepPoint& lhs,
                    const store::SweepPoint& rhs) {
  if (lhs.mean_profit != rhs.mean_profit) {
    return lhs.mean_profit > rhs.mean_profit;
  }
  return lhs.policy.order_up_to_a + 4 * lhs.policy.order_up_to_b <
         rhs.policy.order_up_to_a + 4 * rhs.policy.order_up_to_b;
}

void PrintBaseline(std::ostream& out, const store::StoreConfig& config,
                   const store::StoreAggregate& a) {
  out << "\n1. Average ending inventory (units)\n";
  PrintMeasure(out, "product A", a.ending_inventory_a);
  PrintMeasure(out, "product B", a.ending_inventory_b);

  out << "\n2. Average net profit of the store (LE)\n";
  PrintMeasure(out, "per " + std::to_string(kRunDays) + " days", a.profit);
  PrintMeasure(out, "per day", a.profit, 1.0 / kRunDays);
  PrintMeasure(out, "lost sales A per run (units)", a.lost_sales_a);
  PrintMeasure(out, "lost sales B per run (units)", a.lost_sales_b);

  out << "\n3. Theoretical vs experimental daily demand (units)\n";
  core::PrintTheoryCheck(out, "  product A", config.demand_a.theoretical_mean(),
                         a.demand_a);
  core::PrintTheoryCheck(out, "  product B", config.demand_b.theoretical_mean(),
                         a.demand_b);

  out << "\n4. Theoretical vs experimental lead time (days)\n";
  core::PrintTheoryCheck(out, "  lead time",
                         config.lead_time.theoretical_mean(), a.lead_time);
}

void PrintReviewPeriods(std::ostream& out,
                        const store::StoreExperiment& experiment,
                        const store::StorePolicy& baseline) {
  out << "\n5. Review period N (mA = " << baseline.order_up_to_a
      << ", mB = " << baseline.order_up_to_b << ")\n";
  const std::vector<int> periods = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
  std::vector<store::SweepPoint> points = experiment.RunSweep(
      periods, {baseline.order_up_to_a}, {baseline.order_up_to_b},
      kSweepReplications, kRunDays);
  for (const store::SweepPoint& point : points) {
    PrintSweepPoint(out, point);
  }
  const store::SweepPoint& best =
      *std::min_element(points.begin(), points.end(), MoreProfitable);
  out << "  best review period: N = " << best.policy.review_period_n << "\n";
}

void PrintOrderLevels(std::ostream& out,
                      const store::StoreExperiment& experiment,
                      const store::StorePolicy& baseline) {
  out << "\n6. Order-up-to levels mA and mB (N = " << baseline.review_period_n
      << ")\n";
  std::vector<int> levels_a;
  for (int a = 40; a <= 300; a += 20) {
    levels_a.push_back(a);
  }
  const std::vector<int> levels_b = {10, 20, 30, 40, 50, 60, 70};
  std::vector<store::SweepPoint> points =
      experiment.RunSweep({baseline.review_period_n}, levels_a, levels_b,
                          kSweepReplications, kRunDays);
  std::sort(points.begin(), points.end(), MoreProfitable);

  out << "  best " << kTopPolicies << " of " << points.size()
      << " combinations (" << kSweepReplications << " replications each)\n";
  for (int i = 0; i < kTopPolicies; ++i) {
    PrintSweepPoint(out, points[static_cast<std::size_t>(i)]);
  }
  const store::StoreAggregate base =
      experiment.Run(baseline, kSweepReplications, kRunDays);
  out << "  baseline:\n";
  PrintSweepPoint(
      out, {baseline, base.profit.mean(), base.profit.ConfidenceInterval95()});
}

}  // namespace

void PrintStoreReport(std::ostream& out, core::ProbabilitySource source) {
  const store::StoreConfig config =
      store::MakeStoreConfig(source, kProbabilitySeed);
  PrintHeading(out, std::string("Problem 2: Electric Appliance Store (") +
                        SourceName(source) + ")");
  PrintTable(out, "Product A daily demand (units)", config.demand_a);
  PrintTable(out, "Product B daily demand (units)", config.demand_b);
  PrintTable(out, "Lead time (days)", config.lead_time);
  out << "  baseline policy ";
  PrintPolicy(out, config.policy);
  out << ", " << kReplications << " replications of " << kRunDays
      << " days, mean +/- 95% confidence interval\n";

  const store::StoreExperiment experiment(config, kBaseSeed);
  PrintBaseline(out, config,
                experiment.Run(config.policy, kReplications, kRunDays));
  PrintReviewPeriods(out, experiment, config.policy);
  PrintOrderLevels(out, experiment, config.policy);
}

}  // namespace cli
