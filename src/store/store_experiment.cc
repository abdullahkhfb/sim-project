// src/store/store_experiment.cc

#include "store/store_experiment.h"

#include <utility>

#include "store/store_simulation.h"

namespace store
{

    StoreExperiment::StoreExperiment(StoreConfig config, std::uint64_t base_seed)
        : config_(std::move(config)), base_seed_(base_seed) {}

    std::vector<SweepPoint> StoreExperiment::RunSweep(
        const std::vector<int> &n_values, const std::vector<int> &a_values,
        const std::vector<int> &b_values, int replications, int run_days)
    {

        std::vector<SweepPoint> results;

        // triple nested loop to test all combinations.
        for (int n : n_values)
        {
            for (int mA : a_values)
            {
                for (int mB : b_values)
                {
                    // overwrite the policy in our config.
                    config_.policy.review_period_n = n;
                    config_.policy.order_quantity_a = mA;
                    config_.policy.order_quantity_b = mB;

                    core::WelfordSum profit_accumulator;

                    // run multiple replications.
                    for (int r = 0; r < replications; ++r)
                    {
                        StoreSimulation sim(config_, base_seed_ + r);
                        sim.Start();
                        sim.Run(run_days);

                        profit_accumulator.Add(sim.stats().total_profit);
                    }

                    results.push_back({n, mA, mB,
                                       profit_accumulator.mean(),
                                       profit_accumulator.ConfidenceInterval95()});
                }
            }
        }

        return results;
    }

} // namespace store