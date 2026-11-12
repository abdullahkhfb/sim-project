// Discrete-event model of the medical clinic.

#ifndef MODSIM_CLINIC_CLINIC_SIMULATION_H_
#define MODSIM_CLINIC_CLINIC_SIMULATION_H_

#include <cstddef>
#include <cstdint>
#include <deque>
#include <vector>

#include "clinic/clinic_config.h"
#include "core/event_queue.h"
#include "core/metrics.h"
#include "core/random.h"
#include "core/statistics.h"

namespace clinic {

struct Patient {
  uint64_t id = 0;
  PatientType type = PatientType::kMiddleAge;
  double queue_entry_time = 0.0;  // When the patient joined the current queue.
  double total_wait = 0.0;        // Queueing time accumulated so far.
  bool balk_decided = false;      // The balking draw has already been made.
};

// Counts of patients that have left a queue, by serving or by balking.
struct QueueStats {
  int max_length = 0;  // Patients waiting, not counting the one in service.
  int exits = 0;
  int exits_after_waiting = 0;

  double ProbabilityOfWaiting() const;
};

struct ClinicStats {
  core::WelfordSum interarrival;
  core::WelfordSum nurse_service_middle_age;
  core::WelfordSum nurse_service_elderly;
  core::WelfordSum exam_time_middle_age;
  core::WelfordSum exam_time_elderly;

  core::WelfordSum wait_nurse_middle_age;
  core::WelfordSum wait_nurse_elderly;
  core::WelfordSum wait_doctor_middle_age;
  core::WelfordSum wait_doctor_elderly;
  // Nurse plus doctor waiting, recorded when the examination starts.
  core::WelfordSum wait_total_middle_age;
  core::WelfordSum wait_total_elderly;
  core::WelfordSum wait_total_all;

  QueueStats nurse_queue;
  QueueStats doctor_a_queue;  // Middle-age patients waiting for a doctor.
  QueueStats doctor_b_queue;  // Elderly patients waiting for doctor B.

  core::TimeAverage nurse_idle{1.0};
  std::vector<core::TimeAverage> doctor_idle;  // Indexed from doctor A.

  int total_patients = 0;
  int balked_count = 0;
};

class ClinicSimulation {
 public:
  ClinicSimulation(ClinicConfig config, uint64_t seed);

  // Schedules the random arrival process, with the first arrival at time 0.
  void Start();

  // Schedules one arrival of the given type. Used instead of Start() to drive
  // the model with a fixed patient sequence.
  void ScheduleArrival(double time, PatientType type);

  // Processes one event. Returns false if there was none.
  bool Step();

  // Processes every event up to and including `end_time`.
  void Run(double end_time);

  const ClinicStats& stats() const { return stats_; }
  double current_time() const { return current_time_; }

 private:
  // Events at the same time run in this order, so a server that finishes at
  // time t is free for a patient arriving at t.
  enum EventPriority {
    kFinishPriority = 0,
    kArrivalPriority = 1,
    kBalkCheckPriority = 2,
  };

  void ScheduleNextArrival(double delay);
  void HandleRandomArrival();
  void HandleArrival(Patient patient);
  void HandleNurseFinish(Patient patient);
  void HandleDoctorFinish(std::size_t doctor);
  void HandleBalkCheck(uint64_t patient_id, bool in_nurse_queue);
  bool TryBalk(std::deque<Patient>& queue, QueueStats& queue_stats,
               uint64_t patient_id);

  void TryStartNurse();
  void TryStartDoctors();
  void StartExam(std::size_t doctor, const Patient& patient);
  void ScheduleBalkCheck(const Patient& patient, bool in_nurse_queue);
  void UpdateMaxQueueLengths();

  Patient MakePatient(PatientType type);

  ClinicConfig config_;
  core::EventQueue queue_;
  core::Random rng_;
  ClinicStats stats_;

  double current_time_ = 0.0;
  uint64_t next_patient_id_ = 1;

  std::deque<Patient> nurse_queue_elderly_;
  std::deque<Patient> nurse_queue_middle_age_;
  std::deque<Patient> doctor_a_queue_;
  std::deque<Patient> doctor_b_queue_;

  bool nurse_busy_ = false;
  std::vector<bool> doctor_busy_;
};

}  // namespace clinic

#endif  // MODSIM_CLINIC_CLINIC_SIMULATION_H_
