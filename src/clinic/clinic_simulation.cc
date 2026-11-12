#include "clinic/clinic_simulation.h"

#include <algorithm>
#include <deque>
#include <utility>

#include "core/check.h"

namespace clinic {

namespace {

constexpr std::size_t kDoctorB = 1;

void RecordQueueExit(QueueStats& queue_stats, bool waited) {
  ++queue_stats.exits;
  if (waited) {
    ++queue_stats.exits_after_waiting;
  }
}

Patient PopFront(std::deque<Patient>& queue) {
  Patient patient = queue.front();
  queue.pop_front();
  return patient;
}

}  // namespace

double QueueStats::ProbabilityOfWaiting() const {
  if (exits == 0) {
    return 0.0;
  }
  return static_cast<double>(exits_after_waiting) / exits;
}

ClinicSimulation::ClinicSimulation(ClinicConfig config, uint64_t seed)
    : config_(std::move(config)), rng_(seed) {
  if (config_.num_doctors < 2) {
    core::Die("ClinicSimulation: the clinic needs at least two doctors");
  }
  const std::size_t num_doctors = static_cast<std::size_t>(config_.num_doctors);
  doctor_busy_.assign(num_doctors, false);
  stats_.doctor_idle.assign(num_doctors, core::TimeAverage(1.0));
}

void ClinicSimulation::Start() { ScheduleNextArrival(0.0); }

void ClinicSimulation::ScheduleArrival(double time, PatientType type) {
  queue_.Schedule({time, kArrivalPriority, 0,
                   [this, type]() { HandleArrival(MakePatient(type)); }});
}

bool ClinicSimulation::Step() {
  if (queue_.IsEmpty()) {
    return false;
  }
  core::Event event = queue_.PopNext();
  current_time_ = event.time;
  event.callback();
  return true;
}

void ClinicSimulation::Run(double end_time) {
  while (!queue_.IsEmpty() && queue_.PeekNextTime() <= end_time) {
    Step();
  }
  current_time_ = end_time;
}

Patient ClinicSimulation::MakePatient(PatientType type) {
  Patient patient;
  patient.id = next_patient_id_++;
  patient.type = type;
  patient.queue_entry_time = current_time_;
  return patient;
}

void ClinicSimulation::ScheduleNextArrival(double delay) {
  queue_.Schedule({current_time_ + delay, kArrivalPriority, 0,
                   [this]() { HandleRandomArrival(); }});
}

void ClinicSimulation::HandleRandomArrival() {
  const PatientType type = rng_.Bernoulli(config_.middle_age_probability)
                               ? PatientType::kMiddleAge
                               : PatientType::kElderly;
  HandleArrival(MakePatient(type));

  const double delay = config_.interarrival.Sample(rng_);
  stats_.interarrival.Add(delay);
  ScheduleNextArrival(delay);
}

void ClinicSimulation::HandleArrival(Patient patient) {
  ++stats_.total_patients;
  if (patient.type == PatientType::kElderly) {
    nurse_queue_elderly_.push_back(patient);
  } else {
    nurse_queue_middle_age_.push_back(patient);
    ScheduleBalkCheck(patient, true);
  }
  TryStartNurse();
  UpdateMaxQueueLengths();
}

void ClinicSimulation::TryStartNurse() {
  if (nurse_busy_) {
    return;
  }
  std::deque<Patient>& source = nurse_queue_elderly_.empty()
                                    ? nurse_queue_middle_age_
                                    : nurse_queue_elderly_;
  if (source.empty()) {
    return;
  }

  Patient patient = PopFront(source);
  const bool middle_age = patient.type == PatientType::kMiddleAge;
  const double wait = current_time_ - patient.queue_entry_time;
  patient.total_wait = wait;
  RecordQueueExit(stats_.nurse_queue, wait > 0.0);
  (middle_age ? stats_.wait_nurse_middle_age : stats_.wait_nurse_elderly)
      .Add(wait);

  nurse_busy_ = true;
  stats_.nurse_idle.SetLevel(0.0, current_time_);
  const double duration = (middle_age ? config_.nurse_service_middle_age
                                      : config_.nurse_service_elderly)
                              .Sample(rng_);
  (middle_age ? stats_.nurse_service_middle_age : stats_.nurse_service_elderly)
      .Add(duration);
  queue_.Schedule({current_time_ + duration, kFinishPriority, 0,
                   [this, patient]() { HandleNurseFinish(patient); }});
}

void ClinicSimulation::HandleNurseFinish(Patient patient) {
  nurse_busy_ = false;
  stats_.nurse_idle.SetLevel(1.0, current_time_);

  patient.queue_entry_time = current_time_;
  if (patient.type == PatientType::kElderly) {
    doctor_b_queue_.push_back(patient);
  } else {
    doctor_a_queue_.push_back(patient);
    ScheduleBalkCheck(patient, false);
  }
  TryStartNurse();
  TryStartDoctors();
  UpdateMaxQueueLengths();
}

void ClinicSimulation::TryStartDoctors() {
  for (std::size_t doctor = 0; doctor < doctor_busy_.size(); ++doctor) {
    if (doctor != kDoctorB && !doctor_busy_[doctor] &&
        !doctor_a_queue_.empty()) {
      StartExam(doctor, PopFront(doctor_a_queue_));
    }
  }
  if (!doctor_busy_[kDoctorB]) {
    std::deque<Patient>& source =
        doctor_b_queue_.empty() ? doctor_a_queue_ : doctor_b_queue_;
    if (!source.empty()) {
      StartExam(kDoctorB, PopFront(source));
    }
  }
}

void ClinicSimulation::StartExam(std::size_t doctor, const Patient& patient) {
  const bool middle_age = patient.type == PatientType::kMiddleAge;
  const double wait = current_time_ - patient.queue_entry_time;
  RecordQueueExit(middle_age ? stats_.doctor_a_queue : stats_.doctor_b_queue,
                  wait > 0.0);
  (middle_age ? stats_.wait_doctor_middle_age : stats_.wait_doctor_elderly)
      .Add(wait);
  const double total_wait = patient.total_wait + wait;
  (middle_age ? stats_.wait_total_middle_age : stats_.wait_total_elderly)
      .Add(total_wait);
  stats_.wait_total_all.Add(total_wait);

  doctor_busy_[doctor] = true;
  stats_.doctor_idle[doctor].SetLevel(0.0, current_time_);
  const double duration =
      (middle_age ? config_.exam_middle_age : config_.exam_elderly)
          .Sample(rng_);
  (middle_age ? stats_.exam_time_middle_age : stats_.exam_time_elderly)
      .Add(duration);
  queue_.Schedule({current_time_ + duration, kFinishPriority, 0,
                   [this, doctor]() { HandleDoctorFinish(doctor); }});
}

void ClinicSimulation::HandleDoctorFinish(std::size_t doctor) {
  doctor_busy_[doctor] = false;
  stats_.doctor_idle[doctor].SetLevel(1.0, current_time_);
  TryStartDoctors();
}

void ClinicSimulation::ScheduleBalkCheck(const Patient& patient,
                                         bool in_nurse_queue) {
  if (patient.balk_decided) {
    return;
  }
  const double remaining = config_.balk_wait_threshold - patient.total_wait;
  const uint64_t id = patient.id;
  queue_.Schedule(
      {current_time_ + std::max(0.0, remaining), kBalkCheckPriority, 0,
       [this, id, in_nurse_queue]() { HandleBalkCheck(id, in_nurse_queue); }});
}

void ClinicSimulation::HandleBalkCheck(uint64_t patient_id,
                                       bool in_nurse_queue) {
  if (in_nurse_queue) {
    TryBalk(nurse_queue_middle_age_, stats_.nurse_queue, patient_id);
  } else {
    TryBalk(doctor_a_queue_, stats_.doctor_a_queue, patient_id);
  }
}

bool ClinicSimulation::TryBalk(std::deque<Patient>& queue,
                               QueueStats& queue_stats, uint64_t patient_id) {
  const auto it = std::find_if(queue.begin(), queue.end(),
                               [patient_id](const Patient& patient) {
                                 return patient.id == patient_id;
                               });
  if (it == queue.end()) {
    return false;
  }
  if (rng_.Bernoulli(config_.balk_probability)) {
    queue.erase(it);
    RecordQueueExit(queue_stats, true);
    ++stats_.balked_count;
  } else {
    it->balk_decided = true;
  }
  return true;
}

void ClinicSimulation::UpdateMaxQueueLengths() {
  const int nurse_length = static_cast<int>(nurse_queue_elderly_.size() +
                                            nurse_queue_middle_age_.size());
  stats_.nurse_queue.max_length =
      std::max(stats_.nurse_queue.max_length, nurse_length);
  stats_.doctor_a_queue.max_length =
      std::max(stats_.doctor_a_queue.max_length,
               static_cast<int>(doctor_a_queue_.size()));
  stats_.doctor_b_queue.max_length =
      std::max(stats_.doctor_b_queue.max_length,
               static_cast<int>(doctor_b_queue_.size()));
}

}  // namespace clinic
