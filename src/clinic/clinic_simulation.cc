// src/clinic/clinic_simulation.cc

#include "clinic/clinic_simulation.h"

#include <algorithm>
#include <utility>

namespace clinic
{

    ClinicSimulation::ClinicSimulation(ClinicConfig config, std::uint64_t seed)
        : config_(std::move(config)), rng_(seed) {}

    void ClinicSimulation::Start()
    {
        ScheduleNextArrival(0.0);
    }

    bool ClinicSimulation::Step()
    {
        if (queue_.IsEmpty())
        {
            return false;
        }
        core::Event event = queue_.PopNext();
        current_time_ = event.time;
        event.callback();
        return true;
    }

    void ClinicSimulation::Run(double end_time)
    {
        while (!queue_.IsEmpty() && queue_.PeekNextTime() <= end_time)
        {
            Step();
        }
        current_time_ = end_time;
    }

    void ClinicSimulation::ScheduleNextArrival(double delay)
    {
        queue_.Schedule({current_time_ + delay, 1, 0, [this]()
                         {
                             ProcessNextArrival();
                         }});
    }

    void ClinicSimulation::ProcessNextArrival()
    {
        constexpr double kMiddleAgeProbability = 0.7;

        PatientType type = (rng_.Uniform01() < kMiddleAgeProbability)
                               ? PatientType::kMiddleAge
                               : PatientType::kElderly;

        Patient patient;
        patient.id = next_patient_id_++;
        patient.type = type;
        patient.arrival_time = current_time_;

        HandleArrival(patient);
    }

    void ClinicSimulation::HandleArrival(Patient patient)
    {
        stats_.total_patients++;

        // route to the appropriate nurse queue based on type.
        if (patient.type == PatientType::kElderly)
        {
            nurse_queue_elderly_.push_back(patient);
        }
        else
        {
            nurse_queue_middle_age_.push_back(patient);
        }

        stats_.arrivals_nurse++;

        // Combine both queues for the maximum queue length metric.
        int total_nurse_q = static_cast<int>(nurse_queue_elderly_.size() +
                                             nurse_queue_middle_age_.size());
        stats_.max_queue_nurse = std::max(stats_.max_queue_nurse, total_nurse_q);

        // schedule the balking event if applicable (middle-age only).
        if (patient.type == PatientType::kMiddleAge &&
            config_.balk_mode == BalkMode::kRenegeAfter20Minutes)
        {
            queue_.Schedule({current_time_ + 20.0, 3, 0, [this, patient]()
                             {
                                 HandleBalk(patient);
                             }});
        }

        TryStartNurse();
        ScheduleNextArrival(config_.interarrival.Sample(rng_));
    }

    void ClinicSimulation::HandleBalk(Patient patient)
    {
        // Only Middle-Age patients balk, so we only search that queue.
        auto it = std::find_if(
            nurse_queue_middle_age_.begin(), nurse_queue_middle_age_.end(),
            [&patient](const Patient &p)
            { return p.id == patient.id; });
        bool in_nurse_q = (it != nurse_queue_middle_age_.end());

        auto it_doc = std::find_if(
            doctor_a_queue_.begin(), doctor_a_queue_.end(),
            [&patient](const Patient &p)
            { return p.id == patient.id; });
        bool in_doc_a_q = (it_doc != doctor_a_queue_.end());

        constexpr double kBalkProbability = 0.2;
        if ((in_nurse_q || in_doc_a_q) && rng_.Uniform01() < kBalkProbability)
        {
            stats_.balked_count++;
            if (in_nurse_q)
            {
                nurse_queue_middle_age_.erase(it);
            }
            else if (in_doc_a_q)
            {
                doctor_a_queue_.erase(it_doc);
            }
        }
    }

    void ClinicSimulation::TryStartNurse()
    {
        if (nurse_busy_)
        {
            return;
        }

        Patient patient;
        bool has_patient = false;

        //  check the elderly queue first.
        if (!nurse_queue_elderly_.empty())
        {
            patient = nurse_queue_elderly_.front();
            nurse_queue_elderly_.pop_front();
            has_patient = true;
        }
        // if no elderly, check the middle-age queue.
        else if (!nurse_queue_middle_age_.empty())
        {
            patient = nurse_queue_middle_age_.front();
            nurse_queue_middle_age_.pop_front();
            has_patient = true;
        }

        if (!has_patient)
        {
            return;
        }

        patient.nurse_start_time = current_time_;
        double wait = patient.nurse_start_time - patient.arrival_time;

        if (patient.type == PatientType::kMiddleAge)
        {
            stats_.wait_nurse_middle.Add(wait);
        }
        else
        {
            stats_.wait_nurse_elderly.Add(wait);
        }
        if (wait > 0.0)
        {
            stats_.waits_nurse++;
        }

        stats_.nurse_idle.AddLevel(0.0, current_time_);
        nurse_busy_ = true;

        double duration = (patient.type == PatientType::kMiddleAge)
                              ? config_.nurse_service_middle_age.Sample(rng_)
                              : config_.nurse_service_elderly.Sample(rng_);

        queue_.Schedule({current_time_ + duration, 2, 0, [this, patient]()
                         {
                             Patient finished = patient;
                             finished.nurse_end_time = current_time_;
                             HandleNurseFinish(finished);
                         }});
    }

    void ClinicSimulation::HandleNurseFinish(Patient patient)
    {
        nurse_busy_ = false;
        stats_.nurse_idle.AddLevel(1.0, current_time_);

        if (patient.type == PatientType::kMiddleAge)
        {
            doctor_a_queue_.push_back(patient);
            stats_.max_queue_doctor_a = std::max(
                stats_.max_queue_doctor_a, static_cast<int>(doctor_a_queue_.size()));
        }
        else
        {
            doctor_b_queue_.push_back(patient);
            stats_.max_queue_doctor_b = std::max(
                stats_.max_queue_doctor_b, static_cast<int>(doctor_b_queue_.size()));
        }

        TryStartNurse();
        TryStartDoctor();
    }

    void ClinicSimulation::TryStartDoctor()
    {
        // --- doctor a (only middle-age) ---
        if (!doctor_a_busy_ && !doctor_a_queue_.empty())
        {
            Patient patient = doctor_a_queue_.front();
            doctor_a_queue_.pop_front();

            patient.doctor_start_time = current_time_;
            double wait = patient.doctor_start_time - patient.nurse_end_time;
            stats_.wait_doctor_middle.Add(wait);

            stats_.doctor_a_idle.AddLevel(0.0, current_time_);
            doctor_a_busy_ = true;

            double duration = config_.exam_middle_age.Sample(rng_);
            queue_.Schedule({current_time_ + duration, 2, 0, [this, patient]()
                             {
                                 Patient finished = patient;
                                 finished.doctor_end_time = current_time_;
                                 HandleDoctorFinish(finished, DoctorId::kDoctorA);
                             }});
        }

        // --- doctor b (elderly first, then middle-Age) ---
        if (!doctor_b_busy_ &&
            (!doctor_b_queue_.empty() || !doctor_a_queue_.empty()))
        {
            bool is_elderly = false;
            Patient patient;

            if (!doctor_b_queue_.empty())
            {
                patient = doctor_b_queue_.front();
                doctor_b_queue_.pop_front();
                is_elderly = true;
            }
            else
            {
                patient = doctor_a_queue_.front();
                doctor_a_queue_.pop_front();
            }

            patient.doctor_start_time = current_time_;
            double wait = patient.doctor_start_time - patient.nurse_end_time;
            if (is_elderly)
            {
                stats_.wait_doctor_elderly.Add(wait);
            }
            else
            {
                stats_.wait_doctor_middle.Add(wait);
            }

            stats_.doctor_b_idle.AddLevel(0.0, current_time_);
            doctor_b_busy_ = true;

            double duration = is_elderly ? config_.exam_elderly.Sample(rng_)
                                         : config_.exam_middle_age.Sample(rng_);

            queue_.Schedule({current_time_ + duration, 2, 0, [this, patient]()
                             {
                                 Patient finished = patient;
                                 finished.doctor_end_time = current_time_;
                                 HandleDoctorFinish(finished, DoctorId::kDoctorB);
                             }});
        }
    }

    void ClinicSimulation::HandleDoctorFinish(Patient patient, DoctorId doctor)
    {
        double exam_time = patient.doctor_end_time - patient.doctor_start_time;
        if (patient.type == PatientType::kMiddleAge)
        {
            stats_.exam_time_middle.Add(exam_time);
        }
        else
        {
            stats_.exam_time_elderly.Add(exam_time);
        }

        if (doctor == DoctorId::kDoctorA)
        {
            doctor_a_busy_ = false;
            stats_.doctor_a_idle.AddLevel(1.0, current_time_);
        }
        else
        {
            doctor_b_busy_ = false;
            stats_.doctor_b_idle.AddLevel(1.0, current_time_);
        }

        TryStartDoctor();
    }

} // namespace clinic