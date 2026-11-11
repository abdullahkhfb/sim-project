// src/store/store_simulation.h
//
// defines the discrete-event simulation model for the electric appliance store.

#ifndef MODSIM_STORE_STORE_SIMULATION_H_
#define MODSIM_STORE_STORE_SIMULATION_H_

#include <cstdint>
#include <deque>

#include "core/event_queue.h"
#include "core/random.h"
#include "store/store_config.h"

namespace store
{

    /// @brief represents an order that has been placed but not yet received.
    struct PendingOrder
    {
        int arrival_day = 0;
        int qty_a = 0;
        int qty_b = 0;
    };

    /// @brief accumulates performance measures for the store.
    struct StoreStats
    {
        int current_inventory_a = 100;
        int current_inventory_b = 20;
        int pending_inventory_a = 0; ///< ordered but not yet arrived.
        int pending_inventory_b = 0;

        double total_profit = 0.0;
        int total_days_simulated = 0;

        // track ending inventory at the end of each day for the average.
        double sum_ending_inventory_a = 0.0;
        double sum_ending_inventory_b = 0.0;

        int lost_sales_a = 0;
        int lost_sales_b = 0;
    };

    /// @brief the discrete-event simulation engine for the store.
    class StoreSimulation
    {
    public:
        /// @brief constructs the simulation.
        /// @param config the store configuration.
        /// @param seed the seed for the rng.
        explicit StoreSimulation(StoreConfig config, std::uint64_t seed);

        /// @brief starts the simulation.
        void Start();

        /// @brief processes exactly one event.
        bool Step();

        /// @brief runs the simulation for the specified number of days.
        void Run(int num_days);

        /// @brief returns the collected statistics.
        const StoreStats &stats() const { return stats_; }

    private:
        void HandleBeginOfDay(int day);
        void HandleDemand(int day);
        void HandleEndOfDay(int day);

        void PlaceOrder(int day);

        StoreConfig config_;
        core::EventQueue queue_;
        core::Random rng_;
        StoreStats stats_;

        int current_day_ = 0;
        std::deque<PendingOrder> pending_orders_;
    };

} // namespace store

#endif // MODSIM_STORE_STORE_SIMULATION_H_