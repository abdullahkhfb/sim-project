// src/store/store_simulation.cc

#include "store/store_simulation.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace store
{

    StoreSimulation::StoreSimulation(StoreConfig config, std::uint64_t seed)
        : config_(std::move(config)), rng_(seed) {}

    void StoreSimulation::Start()
    {
        current_day_ = 1;
        // schedule the daily cycle. priorities: 0=begin, 1=demand, 2=end.
        queue_.Schedule({1.0, 0, 0, [this]()
                         { HandleBeginOfDay(current_day_); }});
        queue_.Schedule({1.0, 1, 0, [this]()
                         { HandleDemand(current_day_); }});
        queue_.Schedule({1.0, 2, 0, [this]()
                         { HandleEndOfDay(current_day_); }});
    }

    bool StoreSimulation::Step()
    {
        if (queue_.IsEmpty())
            return false;
        core::Event event = queue_.PopNext();
        event.callback();
        return true;
    }

    void StoreSimulation::Run(int num_days)
    {
        while (!queue_.IsEmpty() && queue_.PeekNextTime() <= num_days)
        {
            Step();
        }
    }

    void StoreSimulation::HandleBeginOfDay(int day)
    {
        // check if any pending orders arrive today.
        while (!pending_orders_.empty() && pending_orders_.front().arrival_day == day)
        {
            PendingOrder order = pending_orders_.front();
            pending_orders_.pop_front();

            stats_.current_inventory_a += order.qty_a;
            stats_.current_inventory_b += order.qty_b;
            stats_.pending_inventory_a -= order.qty_a;
            stats_.pending_inventory_b -= order.qty_b;
        }
    }

    void StoreSimulation::HandleDemand(int /*day*/)
    {
        //  generate daily demand.
        int demand_a = static_cast<int>(config_.demand_a.Sample(rng_));
        int demand_b = static_cast<int>(config_.demand_b.Sample(rng_));

        // satisfy demand for product a.
        int sold_a = std::min(demand_a, stats_.current_inventory_a);
        stats_.current_inventory_a -= sold_a;
        stats_.lost_sales_a += (demand_a - sold_a);
        stats_.total_profit += (sold_a * config_.profit_a);

        // satisfy demand for product b.
        int sold_b = std::min(demand_b, stats_.current_inventory_b);
        stats_.current_inventory_b -= sold_b;
        stats_.lost_sales_b += (demand_b - sold_b);
        stats_.total_profit += (sold_b * config_.profit_b);
    }

    void StoreSimulation::HandleEndOfDay(int day)
    {
        // record end of day inventory for the average.
        stats_.sum_ending_inventory_a += stats_.current_inventory_a;
        stats_.sum_ending_inventory_b += stats_.current_inventory_b;
        stats_.total_days_simulated = day;

        // check if it's a review day.
        if (day % config_.policy.review_period_n == 0)
        {
            PlaceOrder(day);
        }

        // schedule the next day's events.
        double next_time = day + 1.0;
        queue_.Schedule({next_time, 0, 0, [this, day]()
                         { HandleBeginOfDay(day + 1); }});
        queue_.Schedule({next_time, 1, 0, [this, day]()
                         { HandleDemand(day + 1); }});
        queue_.Schedule({next_time, 2, 0, [this, day]()
                         { HandleEndOfDay(day + 1); }});
    }

    void StoreSimulation::PlaceOrder(int day)
    {
        // the policy wants to order up to order_quantity_a and order_quantity_b.
        // but, we must consider current stock, pending orders, AND capacity.

        int target_a = config_.policy.order_quantity_a;
        int target_b = config_.policy.order_quantity_b;

        // calculate available space in cubic feet.
        int current_space = (stats_.current_inventory_a * config_.footprint_a) +
                            (stats_.current_inventory_b * config_.footprint_b) +
                            (stats_.pending_inventory_a * config_.footprint_a) +
                            (stats_.pending_inventory_b * config_.footprint_b);

        int free_space = config_.max_capacity_cubic_feet - current_space;

        // Determine how much we *want* to order.
        int order_a = std::max(0, target_a - stats_.current_inventory_a - stats_.pending_inventory_a);
        int order_b = std::max(0, target_b - stats_.current_inventory_b - stats_.pending_inventory_b);

        // fill a first, then b, based on equal profit/ft3.
        // a takes 1 ft3, b takes 4 ft3.
        if ((order_a * config_.footprint_a) + (order_b * config_.footprint_b) > free_space)
        {
            // not enough space. prioritize (a) cuz it takes less space.
            order_a = std::min(order_a, free_space / config_.footprint_a);
            free_space -= (order_a * config_.footprint_a);

            // fill remaining space with b.
            order_b = std::min(order_b, free_space / config_.footprint_b);
        }

        if (order_a == 0 && order_b == 0)
            return;

        // calculate lead time (in days).
        int lead_time = static_cast<int>(config_.lead_time.Sample(rng_));

        // orders placed at close of business are received at beginning of day + l.
        PendingOrder order;
        order.arrival_day = day + lead_time;
        order.qty_a = order_a;
        order.qty_b = order_b;

        pending_orders_.push_back(order);
        stats_.pending_inventory_a += order_a;
        stats_.pending_inventory_b += order_b;
    }

} // namespace store