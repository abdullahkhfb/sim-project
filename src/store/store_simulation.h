// Discrete-event model of the electric appliance store.

#ifndef MODSIM_STORE_STORE_SIMULATION_H_
#define MODSIM_STORE_STORE_SIMULATION_H_

#include <cstdint>
#include <vector>

#include "core/event_queue.h"
#include "core/random.h"
#include "core/statistics.h"
#include "store/store_config.h"

namespace store {

struct PendingOrder {
  int arrival_day = 0;
  int quantity_a = 0;
  int quantity_b = 0;
};

struct StoreStats {
  double total_profit = 0.0;
  int days_simulated = 0;

  double sum_ending_inventory_a = 0.0;
  double sum_ending_inventory_b = 0.0;

  int units_sold_a = 0;
  int units_sold_b = 0;
  int lost_sales_a = 0;
  int lost_sales_b = 0;
  int units_ordered_a = 0;
  int units_ordered_b = 0;
  int units_received_a = 0;
  int units_received_b = 0;

  core::WelfordSum demand_a;
  core::WelfordSum demand_b;
  core::WelfordSum lead_time;

  // Mean over the simulated days of the inventory at the close of business.
  double AverageEndingInventoryA() const;
  double AverageEndingInventoryB() const;
};

class StoreSimulation {
 public:
  StoreSimulation(StoreConfig config, uint64_t seed);

  // Schedules day 1.
  void Start();

  // Processes one event. Returns false if there was none.
  bool Step();

  // Processes every event of days 1 to `num_days`.
  void Run(int num_days);

  const StoreStats& stats() const { return stats_; }
  int inventory_a() const { return inventory_a_; }
  int inventory_b() const { return inventory_b_; }
  const std::vector<PendingOrder>& pending_orders() const {
    return pending_orders_;
  }

 private:
  // Events of the same day run in this order.
  enum EventPriority {
    kBeginOfDayPriority = 0,
    kDemandPriority = 1,
    kEndOfDayPriority = 2,
  };

  void ScheduleDay(int day);
  void HandleBeginOfDay(int day);
  void HandleDemand();
  void HandleEndOfDay(int day);
  void PlaceOrder(int day);

  StoreConfig config_;
  core::EventQueue queue_;
  core::Random rng_;
  StoreStats stats_;

  int inventory_a_;
  int inventory_b_;
  std::vector<PendingOrder> pending_orders_;
};

}  // namespace store

#endif  // MODSIM_STORE_STORE_SIMULATION_H_
