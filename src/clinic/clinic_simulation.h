// src/clinic/clinic_simulation.h
//
// defines the discrete-event simulation model for the clinic.

#ifndef MODSIM_CLINIC_CLINIC_SIMULATION_H_
#define MODSIM_CLINIC_CLINIC_SIMULATION_H_

#include <cstdint>
#include <deque>

#include "clinic/clinic_config.h"
#include "core/event_queue.h"
#include "core/metrics.h"
#include "core/random.h"
#include "core/statistics.h"

namespace clinic
{

    /// @brief Represents a single patient traversing the clinic.
    struct Patient
    {
        std::uint64_t id = 0;                       ///< unique patient identifier.
        PatientType type = PatientType::kMiddleAge; ///< middle-age or elderly.
        double arrival_time = 0.0;                  ///< time patient entered.
        double nurse_start_time = 0.0;              ///< time nurse began vitals.
        double nurse_end_time = 0.0;                ///< time nurse finished vitals.
        double doctor_start_time = 0.0;             ///< time doctor began exam.
        double doctor_end_time = 0.0;               ///< time doctor finished exam.
    };

    /// @brief identifiers for the two doctors in the clinic.

    enum class DoctorId
    {
        kDoctorA, ///< first doctor (primarily middle-age patients).
        kDoctorB, ///< second doctor (primarily elderly patients).
    };

    /// @brief accumulates all performance measures.
    struct ClinicStats
    {
        // Q1: average examination time.
        core::WelfordSum exam_time_middle;
        core::WelfordSum exam_time_elderly;

        // Q2: average waiting time in the queues.
        core::WelfordSum wait_nurse_middle;
        core::WelfordSum wait_nurse_elderly;
        core::WelfordSum wait_doctor_middle;
        core::WelfordSum wait_doctor_elderly;

        // Q3: maximum queue length.
        int max_queue_nurse = 0;
        int max_queue_doctor_a = 0;
        int max_queue_doctor_b = 0;

        // Q4: probability that patients wait in each queue.
        int arrivals_nurse = 0;
        int waits_nurse = 0;

        // Q5: portion of idle time.
        core::TimeAverage nurse_idle;
        core::TimeAverage doctor_a_idle;
        core::TimeAverage doctor_b_idle;

        // general metrics.
        int balked_count = 0;
        int total_patients = 0;
    };

    /// @brief the discrete-event simulation engine for the clinic.

    class ClinicSimulation
    {
    public:
        /// @brief constructs the simulation.
        /// @param config the clinic configuration.
        /// @param seed the seed for the simulation's rng.
        explicit ClinicSimulation(ClinicConfig config, std::uint64_t seed);

        /// @brief schedules the first patient arrival to start the simulation.
        void Start();

        /// @brief processes exactly one event from the event queue.
        /// @return true if an event was processed, false if the queue is empty.
        bool Step();

        /// @brief runs the simulation until the specified time.
        /// @param end_time the absolute time to stop the simulation.
        void Run(double end_time);

        /// @brief returns the collected statistics.
        const ClinicStats &stats() const { return stats_; }

        /// @brief returns the current simulation time.
        double current_time() const { return current_time_; }

    private:
        /// @brief handles a new patient arriving at the clinic.
        void HandleArrival(Patient patient);

        /// @brief handles a patient finishing with the nurse.
        void HandleNurseFinish(Patient patient);

        /// @brief handles a doctor finishing an examination.
        void HandleDoctorFinish(Patient patient, DoctorId doctor);

        /// @brief handles a middle-age patient deciding to balk after 20 mins.
        void HandleBalk(Patient patient);

        /// @brief schedules the next patient arrival using the interarrival dist.
        void ScheduleNextArrival(double delay);

        /// @brief creates a new patient and sends them to the arrival handler.
        void ProcessNextArrival();

        /// @brief attempts to assign a patient to the nurse if the nurse is free.
        void TryStartNurse();

        /// @brief attempts to assign patients to the doctors if they are free.
        void TryStartDoctor();

        ClinicConfig config_;    ///< the rules and distributions.
        core::EventQueue queue_; ///< the fle.
        core::Random rng_;       ///< the random number generator.
        ClinicStats stats_;      ///< accumulated metrics.

        double current_time_ = 0.0;         ///< the simulation clock.
        std::uint64_t next_patient_id_ = 1; ///< counter for unique patient IDs.

        // queue states.
        std::deque<Patient> nurse_queue_elderly_;    ///< elderly waiting for nurse.
        std::deque<Patient> nurse_queue_middle_age_; ///< middle-age waiting.
        std::deque<Patient> doctor_a_queue_;         ///< middle-age for doctor a.
        std::deque<Patient> doctor_b_queue_;         ///< elderly for doctor b.

        // Server states.
        bool nurse_busy_ = false;    ///< true if the nurse is occupied.
        bool doctor_a_busy_ = false; ///< true if Doctor A is occupied.
        bool doctor_b_busy_ = false; ///< true if Doctor B is occupied.
    };

} // namespace clinic

#endif // MODSIM_CLINIC_CLINIC_SIMULATION_H_