// Configuration and probability tables of the electric appliance store model.

#ifndef MODSIM_STORE_STORE_CONFIG_H_
#define MODSIM_STORE_STORE_CONFIG_H_

#include <cstdint>

#include "core/discrete_distribution.h"

namespace store {

// Every `review_period_n` days, at the close of business, the store orders
// enough units to bring its inventory position (on hand plus on order) up to
// `order_up_to_a` and `order_up_to_b`, as far as the shelf space allows.
// Space is given to product A first.
struct StorePolicy {
  int review_period_n = 4;
  int order_up_to_a = 160;
  int order_up_to_b = 40;
};

// An order placed at the close of day d with lead time L is received at the
// beginning of day d + L.
struct StoreConfig {
  core::DiscreteDistribution demand_a;
  core::DiscreteDistribution demand_b;
  core::DiscreteDistribution lead_time;
  int capacity_cubic_feet = 300;
  int footprint_a = 1;
  int footprint_b = 4;
  double profit_a = 20.0;
  double profit_b = 80.0;
  int initial_inventory_a = 100;
  int initial_inventory_b = 20;
  StorePolicy policy{};
};

// Builds the store tables. With ProbabilitySource::kSpecification the tables
// are those of the project description. With kRandom every table keeps its
// number of outcomes but gets new random outcomes (distinct integer units or
// days) and random probabilities, drawn from a generator seeded with `seed`.
StoreConfig MakeStoreConfig(core::ProbabilitySource source, uint64_t seed);

}  // namespace store

#endif  // MODSIM_STORE_STORE_CONFIG_H_
