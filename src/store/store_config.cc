// src/store/store_config.cc

#include "store/store_config.h"

#include <vector>

namespace store
{
    namespace
    {

        /// @brief generates a random probability distribution.
        std::vector<double> GenerateRandomProbabilities(int size, core::Random &rng)
        {
            std::vector<double> probs(size);
            double sum = 0.0;
            for (int i = 0; i < size; ++i)
            {
                probs[i] = rng.Uniform(0.1, 1.0);
                sum += probs[i];
            }
            for (int i = 0; i < size; ++i)
            {
                probs[i] /= sum;
            }
            return probs;
        }

    } // namespace

    StoreConfig MakeDefaultConfig(std::uint64_t seed, bool randomize_probabilities)
    {
        core::Random rng(seed);

        std::vector<double> demand_a_values = {5.0, 10.0, 15.0, 20.0, 25.0};
        std::vector<double> demand_b_values = {3.0, 4.0, 5.0};
        std::vector<double> lead_time_values = {1.0, 2.0, 3.0};

        std::vector<double> demand_a_probs;
        std::vector<double> demand_b_probs;
        std::vector<double> lead_time_probs;

        if (randomize_probabilities)
        {
            demand_a_probs = GenerateRandomProbabilities(5, rng);
            demand_b_probs = GenerateRandomProbabilities(3, rng);
            lead_time_probs = GenerateRandomProbabilities(3, rng);
        }
        else
        {
            demand_a_probs = {0.05, 0.10, 0.25, 0.30, 0.30};
            demand_b_probs = {0.50, 0.35, 0.15};
            lead_time_probs = {0.40, 0.35, 0.25};
        }

        // create the distributions directly.
        core::DiscreteDistribution demand_a(demand_a_values, demand_a_probs);
        core::DiscreteDistribution demand_b(demand_b_values, demand_b_probs);
        core::DiscreteDistribution lead_time(lead_time_values, lead_time_probs);

        // return the struct using aggregate initialization.
        return StoreConfig{
            demand_a, demand_b, lead_time, 300, // max_capacity_cubic_feet
            1,                                  // footprint_a
            4,                                  // footprint_b
            20.0,                               // profit_a
            80.0,                               // profit_b
            StorePolicy{}};

    } // namespace store
}