// src/store/store_experiment.h

#ifndef MODSIM_STORE_STORE_EXPERIMENT_H_
#define MODSIM_STORE_STORE_EXPERIMENT_H_

#include <cstdint>
#include <vector>

#include "core/statistics.h"
#include "store/store_config.h"

namespace store
{

    /// @brief holds the average result for a single policy combination.
    struct SweepPoint
    {
        int n;
        int mA;
        int mB;
        double mean_profit;
        double ci95_profit;
    };

    /// @brief runs a grid search over different policy parameters.

    class StoreExperiment
    {
    public:
        /// @brief constructs the experiment.
        /// @param config the base store configuration.
        /// @param base_seed the starting seed for the replications.

        StoreExperiment(StoreConfig config, std::uint64_t base_seed);

        /// @brief runs the parameter sweep.
        /// @param n_values a list of review periods to test.
        /// @param a_values a list of order quantities for a to test.
        /// @param b_values a list of order quantities for b to test.
        /// @param replications the number of runs per combination.
        /// @param run_days The length of each run.
        /// @return a vector of results, one for each combination.

        std::vector<SweepPoint> RunSweep(const std::vector<int> &n_values,
                                         const std::vector<int> &a_values,
                                         const std::vector<int> &b_values,
                                         int replications,
                                         int run_days);

    private:
        StoreConfig config_;
        std::uint64_t base_seed_;
    };

} // namespace store

#endif // MODSIM_STORE_STORE_EXPERIMENT_H_