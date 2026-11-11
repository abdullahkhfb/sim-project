// src/clinic/clinic_experiment.cc

#include "clinic/clinic_experiment.h"

#include <utility>

#include "clinic/clinic_simulation.h"

namespace clinic
{

    ClinicExperiment::ClinicExperiment(ClinicConfig config, std::uint64_t base_seed)
        : config_(std::move(config)), base_seed_(base_seed) {}

    ClinicAggregate ClinicExperiment::Run(int replications, double run_length)
    {
        ClinicAggregate agg;

        for (int r = 0; r < replications; ++r)
        {
            // run the simulation with a unique seed for each replication.
            ClinicSimulation sim(config_, base_seed_ + r);
            sim.Start();
            sim.Run(run_length);

            const auto &stats = sim.stats();

            // add the means from this run to our aggregate.
            agg.exam_middle.Add(stats.exam_time_middle.mean());
            agg.exam_elderly.Add(stats.exam_time_elderly.mean());

            agg.wait_nurse_middle.Add(stats.wait_nurse_middle.mean());
            agg.wait_nurse_elderly.Add(stats.wait_nurse_elderly.mean());
            agg.wait_doctor_middle.Add(stats.wait_doctor_middle.mean());
            agg.wait_doctor_elderly.Add(stats.wait_doctor_elderly.mean());

            agg.max_queue_nurse.Add(static_cast<double>(stats.max_queue_nurse));
            agg.max_queue_doctor_a.Add(static_cast<double>(stats.max_queue_doctor_a));
            agg.max_queue_doctor_b.Add(static_cast<double>(stats.max_queue_doctor_b));

            // convert idle fractions to percentages.
            agg.idle_nurse.Add(stats.nurse_idle.GetAverage(run_length) * 100.0);
            agg.idle_doctor_a.Add(stats.doctor_a_idle.GetAverage(run_length) * 100.0);
            agg.idle_doctor_b.Add(stats.doctor_b_idle.GetAverage(run_length) * 100.0);

            agg.balked_count.Add(static_cast<double>(stats.balked_count));
            agg.total_patients.Add(static_cast<double>(stats.total_patients));
        }

        return agg;
    }

} // namespace clinic