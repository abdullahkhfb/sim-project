// src/store/store_config.h

#ifndef MODSIM_STORE_STORE_CONFIG_H_
#define MODSIM_STORE_STORE_CONFIG_H_

#include <cstdint>

#include "core/discrete_distribution.h"
#include "core/random.h"

namespace store
{

    /// @brief defines the parameters for the store's inventory policy.

    struct StorePolicy
    {
        int review_period_n = 4;    ///< review inventory every n days.
        int order_quantity_a = 160; ///< target order quantity for product a.
        int order_quantity_b = 40;  ///< target order quantity for product b.
    };

    /// @brief all configuration parameters for the store simulation.

    struct StoreConfig
    {
        core::DiscreteDistribution demand_a;
        core::DiscreteDistribution demand_b;
        core::DiscreteDistribution lead_time;

        int max_capacity_cubic_feet = 300;
        int footprint_a = 1; ///< space taken by product a (1 ft^3).
        int footprint_b = 4; ///< space taken by product b (4 ft^3).

        double profit_a = 20.0; ///< net profit per unit of a.
        double profit_b = 80.0; ///< net profit per unit of b.

        StorePolicy policy;
    };

    /// @brief builds the configuration for a store simulation.
    /// @param seed the seed for the RNG used to generate probabilities.
    /// @param randomize_probabilities whether to use random weights.
    /// @return a StoreConfig.
    StoreConfig MakeDefaultConfig(std::uint64_t seed,
                                  bool randomize_probabilities = true);

} // namespace store

#endif // MODSIM_STORE_STORE_CONFIG_H_