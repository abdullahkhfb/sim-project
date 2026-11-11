// src/clinic/clinic_config.h
//
// defines the configuration and probability tables for the clinic model.

#ifndef MODSIM_CLINIC_CLINIC_CONFIG_H_
#define MODSIM_CLINIC_CLINIC_CONFIG_H_

#include "core/discrete_distribution.h"

namespace clinic
{

    /// @brief The two patient categories defined by the project specification.

    enum class PatientType
    {
        kMiddleAge, ///< patients younger than 60 years.
        kElderly,   ///< patients older than 60 years.
    };

    /// @brief The rule by which MiddleAge patients may leave the clinic.
    ///
    /// the specification is ambiguous about when the 20% balk decision is made.
    /// we model it as reneging: the patient joins the queue, and at arrival + 20
    /// minutes, a Bernoulli(0.2) draw decides whether they leave. this will be
    /// documented in the report as an explicit modelling assumption.
    enum class BalkMode
    {
        kRenegeAfter20Minutes, ///< abandon timer with 20% probability at timeout.
        kDisabled,             ///< no patients balk (used for comparison runs).
    };

    /// @brief all configuration parameters for a clinic simulation.
    struct ClinicConfig
    {
        core::DiscreteDistribution interarrival;
        core::DiscreteDistribution nurse_service_middle_age;
        core::DiscreteDistribution nurse_service_elderly;
        core::DiscreteDistribution exam_middle_age;
        core::DiscreteDistribution exam_elderly;
        int num_doctors = 2; ///< 2 by default 3 for question 8.
        BalkMode balk_mode = BalkMode::kRenegeAfter20Minutes;
    };

    /// @brief builds the configuration for a clinic simulation.
    ///
    /// @param seed the seed for the rng used to generate probabilities.
    /// @param randomize_probabilities whether to use random weights.
    /// @return a ClinicConfig.
    ClinicConfig MakeDefaultConfig(std::uint64_t seed, bool randomize_probabilities = true);

} // namespace clinic

#endif // MODSIM_CLINIC_CLINIC_CONFIG_H_