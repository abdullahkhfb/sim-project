// src/clinic/clinic_experiment.h
//
// runs multiple replications of the clinic simulation and aggregates results.

#ifndef MODSIM_CLINIC_CLINIC_EXPERIMENT_H_
#define MODSIM_CLINIC_CLINIC_EXPERIMENT_H_

#include <cstdint>

#include "clinic/clinic_config.h"
#include "core/statistics.h"

namespace clinic
{

    /// @brief holds aggregated statistics across multiple replications.

    struct ClinicAggregate
    {
        core::WelfordSum exam_middle;
        core::WelfordSum exam_elderly;

        core::WelfordSum wait_nurse_middle;
        core::WelfordSum wait_nurse_elderly;
        core::WelfordSum wait_doctor_middle;
        core::WelfordSum wait_doctor_elderly;

        core::WelfordSum max_queue_nurse;
        core::WelfordSum max_queue_doctor_a;
        core::WelfordSum max_queue_doctor_b;

        // idle fractions are stored as percentages (0.0 to 100.0).
        core::WelfordSum idle_nurse;
        core::WelfordSum idle_doctor_a;
        core::WelfordSum idle_doctor_b;

        core::WelfordSum balked_count;
        core::WelfordSum total_patients;
    };

    /// @brief Manages the execution of multiple independent simulation runs.
    class ClinicExperiment
    {
    public:
        /// @brief constructs the experiment.
        /// @param config the clinic configuration.
        /// @param base_seed the starting seed.

        ClinicExperiment(ClinicConfig config, std::uint64_t base_seed);

        /// @brief runs R independent replications and aggregates the results.
        /// @param replications the number of runs.
        /// @param run_length the length of each run in minutes.
        /// @return the aggregated statistics.

        ClinicAggregate Run(int replications, double run_length);

    private:
        ClinicConfig config_;
        std::uint64_t base_seed_;
    };

} // namespace clinic

#endif // MODSIM_CLINIC_CLINIC_EXPERIMENT_H_