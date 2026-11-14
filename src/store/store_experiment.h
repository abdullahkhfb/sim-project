// Replications of the store simulation and sweeps over inventory policies.

#ifndef MODSIM_STORE_STORE_EXPERIMENT_H_
#define MODSIM_STORE_STORE_EXPERIMENT_H_

#include <cstdint>
#include <vector>

#include "core/statistics.h"
#include "store/store_config.h"

namespace store {

// The sampled demands and lead times pool every sample of every replication;
// every other WelfordSum holds one observation per replication.
struct StoreAggregate {
  core::WelfordSum profit;
  core::WelfordSum ending_inventory_a;
  core::WelfordSum ending_inventory_b;
  core::WelfordSum lost_sales_a;
  core::WelfordSum lost_sales_b;
  core::WelfordSum demand_a;
  core::WelfordSum demand_b;
  core::WelfordSum lead_time;

  // The net profit of each replication, in replication order.
  std::vector<double> run_profit;
};

struct SweepPoint {
  StorePolicy policy;
  double mean_profit;
  double ci95_profit;
};

class StoreExperiment {
 public:
  StoreExperiment(StoreConfig config, uint64_t base_seed);

  // Runs `replications` simulations of `run_days` days under `policy`,
  // replication r seeded with base_seed + r.
  StoreAggregate Run(const StorePolicy& policy, int replications,
                     int run_days) const;

  // Runs every combination of the given review periods and order-up-to
  // levels. Every combination uses the same seeds.
  std::vector<SweepPoint> RunSweep(const std::vector<int>& review_periods,
                                   const std::vector<int>& order_up_to_a,
                                   const std::vector<int>& order_up_to_b,
                                   int replications, int run_days) const;

 private:
  StoreConfig config_;
  uint64_t base_seed_;
};

}  // namespace store

#endif  // MODSIM_STORE_STORE_EXPERIMENT_H_
