#include "store/store_simulation.h"

#include <algorithm>
#include <utility>

namespace store {

double StoreStats::AverageEndingInventoryA() const {
  return days_simulated == 0 ? 0.0 : sum_ending_inventory_a / days_simulated;
}

double StoreStats::AverageEndingInventoryB() const {
  return days_simulated == 0 ? 0.0 : sum_ending_inventory_b / days_simulated;
}

StoreSimulation::StoreSimulation(StoreConfig config, uint64_t seed)
    : config_(std::move(config)),
      rng_(seed),
      inventory_a_(config_.initial_inventory_a),
      inventory_b_(config_.initial_inventory_b) {}

void StoreSimulation::Start() { ScheduleDay(1); }

bool StoreSimulation::Step() {
  if (queue_.IsEmpty()) {
    return false;
  }
  queue_.PopNext().callback();
  return true;
}

void StoreSimulation::Run(int num_days) {
  while (!queue_.IsEmpty() && queue_.PeekNextTime() <= num_days) {
    Step();
  }
}

void StoreSimulation::ScheduleDay(int day) {
  const double time = day;
  queue_.Schedule(
      {time, kBeginOfDayPriority, 0, [this, day]() { HandleBeginOfDay(day); }});
  queue_.Schedule({time, kDemandPriority, 0, [this]() { HandleDemand(); }});
  queue_.Schedule(
      {time, kEndOfDayPriority, 0, [this, day]() { HandleEndOfDay(day); }});
}

void StoreSimulation::HandleBeginOfDay(int day) {
  const auto arrived = std::stable_partition(
      pending_orders_.begin(), pending_orders_.end(),
      [day](const PendingOrder& order) { return order.arrival_day > day; });
  for (auto it = arrived; it != pending_orders_.end(); ++it) {
    inventory_a_ += it->quantity_a;
    inventory_b_ += it->quantity_b;
    stats_.units_received_a += it->quantity_a;
    stats_.units_received_b += it->quantity_b;
  }
  pending_orders_.erase(arrived, pending_orders_.end());
}

void StoreSimulation::HandleDemand() {
  const double demand_a = config_.demand_a.Sample(rng_);
  const double demand_b = config_.demand_b.Sample(rng_);
  stats_.demand_a.Add(demand_a);
  stats_.demand_b.Add(demand_b);

  const int sold_a = std::min(static_cast<int>(demand_a), inventory_a_);
  const int sold_b = std::min(static_cast<int>(demand_b), inventory_b_);
  inventory_a_ -= sold_a;
  inventory_b_ -= sold_b;
  stats_.units_sold_a += sold_a;
  stats_.units_sold_b += sold_b;
  stats_.lost_sales_a += static_cast<int>(demand_a) - sold_a;
  stats_.lost_sales_b += static_cast<int>(demand_b) - sold_b;
  stats_.total_profit += sold_a * config_.profit_a + sold_b * config_.profit_b;
}

void StoreSimulation::HandleEndOfDay(int day) {
  stats_.sum_ending_inventory_a += inventory_a_;
  stats_.sum_ending_inventory_b += inventory_b_;
  stats_.days_simulated = day;

  if (day % config_.policy.review_period_n == 0) {
    PlaceOrder(day);
  }
  ScheduleDay(day + 1);
}

void StoreSimulation::PlaceOrder(int day) {
  int position_a = inventory_a_;
  int position_b = inventory_b_;
  for (const PendingOrder& order : pending_orders_) {
    position_a += order.quantity_a;
    position_b += order.quantity_b;
  }

  int quantity_a = std::max(0, config_.policy.order_up_to_a - position_a);
  int quantity_b = std::max(0, config_.policy.order_up_to_b - position_b);

  const int committed_space =
      position_a * config_.footprint_a + position_b * config_.footprint_b;
  int free_space = std::max(0, config_.capacity_cubic_feet - committed_space);
  quantity_a = std::min(quantity_a, free_space / config_.footprint_a);
  free_space -= quantity_a * config_.footprint_a;
  quantity_b = std::min(quantity_b, free_space / config_.footprint_b);

  if (quantity_a == 0 && quantity_b == 0) {
    return;
  }

  const double lead_time = config_.lead_time.Sample(rng_);
  stats_.lead_time.Add(lead_time);
  pending_orders_.push_back(
      {day + static_cast<int>(lead_time), quantity_a, quantity_b});
  stats_.units_ordered_a += quantity_a;
  stats_.units_ordered_b += quantity_b;
}

}  // namespace store
