// src/clinic/clinic_config.cc

#include "clinic/clinic_config.h"

#include <vector>

namespace clinic
{

    namespace
    {

        /// @brief generates a random probability distribution that sums to 1.0.
        /// @param size the number of outcomes.
        /// @param rng the random number generator.
        /// @return A vector of probabilities.
        std::vector<double> GenerateRandomProbabilities(int size, core::Random &rng)
        {
            std::vector<double> probs(size);
            double sum = 0.0;
            for (int i = 0; i < size; ++i)
            {
                // generate a random weight between 0.1 and 1.0.
                probs[i] = rng.Uniform(0.1, 1.0);
                sum += probs[i];
            }
            // Normalize the weights so they sum to exactly 1.0.
            for (int i = 0; i < size; ++i)
            {
                probs[i] /= sum;
            }
            return probs;
        }

    } // namespace

    ClinicConfig MakeDefaultConfig(std::uint64_t seed, bool randomize_probabilities)
    {
        core::Random rng(seed);

        // the values (outcomes) remain fixed.
        std::vector<double> interarrival_values = {2.0, 5.0, 7.0};
        std::vector<double> exam_middle_values = {5.0, 7.0, 10.0};
        std::vector<double> exam_elderly_values = {7.0, 10.0, 15.0};

        std::vector<double> interarrival_probs;
        std::vector<double> exam_middle_probs;
        std::vector<double> exam_elderly_probs;

        if (randomize_probabilities)
        {
            // generate probabilities using the RNG.
            interarrival_probs = GenerateRandomProbabilities(3, rng);
            exam_middle_probs = GenerateRandomProbabilities(3, rng);
            exam_elderly_probs = GenerateRandomProbabilities(3, rng);
        }
        else
        {
            // use the exact tables from the assignment.
            interarrival_probs = {0.15, 0.25, 0.60};
            exam_middle_probs = {0.20, 0.40, 0.40};
            exam_elderly_probs = {0.30, 0.40, 0.30};
        }

        // create the distributions directly.
        core::DiscreteDistribution interarrival(interarrival_values, interarrival_probs);
        core::DiscreteDistribution nurse_middle({2.0}, {1.0});
        core::DiscreteDistribution nurse_elderly({4.0}, {1.0});
        core::DiscreteDistribution exam_middle(exam_middle_values, exam_middle_probs);
        core::DiscreteDistribution exam_elderly(exam_elderly_values, exam_elderly_probs);

        return ClinicConfig{
            interarrival, nurse_middle, nurse_elderly, exam_middle, exam_elderly
            // num_doctors and balk_mode will use their default values defined in the header
        };
    }
} // namespace clinic