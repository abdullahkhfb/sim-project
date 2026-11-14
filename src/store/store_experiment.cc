#include "store/store_experiment.h"

#include <utility>
#include <vector>

#include "store/store_simulation.h"

namespace store {

StoreExperiment::StoreExperiment(StoreConfig config, uint64_t base_seed)
    : config_(std::move(config)), base_seed_(base_seed) {}

StoreAggregate StoreExperiment::Run(const StorePolicy& policy, int replications,
                                    int run_days) const {
  StoreConfig config = config_;
  config.policy = policy;

  StoreAggregate aggregate;
  for (int r = 0; r < replications; ++r) {
    StoreSimulation simulation(config, base_seed_ + static_cast<uint64_t>(r));
    simulation.Start();
    simulation.Run(run_days);
    const StoreStats& stats = simulation.stats();

    aggregate.profit.Add(stats.total_profit);
    aggregate.run_profit.push_back(stats.total_profit);
    aggregate.ending_inventory_a.Add(stats.AverageEndingInventoryA());
    aggregate.ending_inventory_b.Add(stats.AverageEndingInventoryB());
    aggregate.lost_sales_a.Add(stats.lost_sales_a);
    aggregate.lost_sales_b.Add(stats.lost_sales_b);
    aggregate.demand_a.Merge(stats.demand_a);
    aggregate.demand_b.Merge(stats.demand_b);
    aggregate.lead_time.Merge(stats.lead_time);
  }
  return aggregate;
}

std::vector<SweepPoint> StoreExperiment::RunSweep(
    const std::vector<int>& review_periods,
    const std::vector<int>& order_up_to_a,
    const std::vector<int>& order_up_to_b, int replications,
    int run_days) const {
  std::vector<SweepPoint> points;
  for (int n : review_periods) {
    for (int a : order_up_to_a) {
      for (int b : order_up_to_b) {
        const StorePolicy policy{n, a, b};
        const StoreAggregate aggregate = Run(policy, replications, run_days);
        points.push_back({policy, aggregate.profit.mean(),
                          aggregate.profit.ConfidenceInterval95()});
      }
    }
  }
  return points;
}

}  // namespace store
