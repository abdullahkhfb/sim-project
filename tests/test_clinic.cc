// Tests of the medical clinic model. Expected values come from the project
// description (tables and rules) or from hand-simulated scenarios, not from
// the implementation under test.

#include <gtest/gtest.h>

#include <cmath>
#include <vector>

#include "clinic/clinic_config.h"
#include "clinic/clinic_experiment.h"
#include "clinic/clinic_simulation.h"
#include "core/discrete_distribution.h"

namespace clinic {
namespace {

using core::DiscreteDistribution;
using core::ProbabilitySource;
using Values = std::vector<double>;

DiscreteDistribution Constant(double value) {
  return DiscreteDistribution({value}, {1.0});
}

// A deterministic clinic: constant inter-arrival and examination times, the
// nurse times of the project description (2 and 4 minutes), middle-age
// patients only and no balking.
ClinicConfig FixedConfig(double interarrival, double exam_middle_age,
                         double exam_elderly) {
  ClinicConfig config = MakeClinicConfig(ProbabilitySource::kSpecification, 0);
  config.interarrival = Constant(interarrival);
  config.exam_middle_age = Constant(exam_middle_age);
  config.exam_elderly = Constant(exam_elderly);
  config.middle_age_probability = 1.0;
  config.balk_probability = 0.0;
  return config;
}

TEST(ClinicConfigTest, SpecificationMatchesProjectTables) {
  const ClinicConfig config =
      MakeClinicConfig(ProbabilitySource::kSpecification, 123);

  // Table 1: time between arrivals.
  EXPECT_EQ(config.interarrival.values(), (Values{2, 5, 7, 10}));
  EXPECT_EQ(config.interarrival.probabilities(),
            (Values{0.15, 0.25, 0.30, 0.30}));
  // Table 2: middle-age examination time.
  EXPECT_EQ(config.exam_middle_age.values(), (Values{5, 7, 10}));
  EXPECT_EQ(config.exam_middle_age.probabilities(), (Values{0.2, 0.4, 0.4}));
  // Table 3: elderly examination time.
  EXPECT_EQ(config.exam_elderly.values(), (Values{7, 10, 15}));
  EXPECT_EQ(config.exam_elderly.probabilities(), (Values{0.2, 0.5, 0.3}));
  // Nurse: 2 minutes for middle-age, 4 for elderly patients.
  EXPECT_EQ(config.nurse_service_middle_age.values(), (Values{2}));
  EXPECT_EQ(config.nurse_service_elderly.values(), (Values{4}));
  // Patient mix, balking and staffing.
  EXPECT_EQ(config.middle_age_probability, 0.7);
  EXPECT_EQ(config.balk_probability, 0.2);
  EXPECT_EQ(config.balk_wait_threshold, 20.0);
  EXPECT_EQ(config.num_doctors, 2);
}

TEST(ClinicConfigTest, SpecificationTheoreticalMeans) {
  const ClinicConfig config =
      MakeClinicConfig(ProbabilitySource::kSpecification, 0);
  // 2*0.15 + 5*0.25 + 7*0.3 + 10*0.3.
  EXPECT_NEAR(config.interarrival.theoretical_mean(), 6.65, 1e-12);
  // 5*0.2 + 7*0.4 + 10*0.4.
  EXPECT_NEAR(config.exam_middle_age.theoretical_mean(), 7.8, 1e-12);
  // 7*0.2 + 10*0.5 + 15*0.3.
  EXPECT_NEAR(config.exam_elderly.theoretical_mean(), 10.9, 1e-12);
}

// Checks that `d` has `size` strictly increasing integer outcomes inside
// [low, high] and probabilities that are positive and sum to 1.
void ExpectRandomTable(const DiscreteDistribution& d, std::size_t size,
                       double low, double high) {
  ASSERT_EQ(d.values().size(), size);
  double sum = 0.0;
  for (std::size_t i = 0; i < size; ++i) {
    EXPECT_EQ(d.values()[i], std::floor(d.values()[i]));
    EXPECT_GE(d.values()[i], low);
    EXPECT_LE(d.values()[i], high);
    if (i > 0) {
      EXPECT_GT(d.values()[i], d.values()[i - 1]);
    }
    EXPECT_GT(d.probabilities()[i], 0.0);
    sum += d.probabilities()[i];
  }
  EXPECT_NEAR(sum, 1.0, 1e-12);
}

TEST(ClinicConfigTest, RandomRandomisesOutcomesAndProbabilities) {
  const ClinicConfig spec =
      MakeClinicConfig(ProbabilitySource::kSpecification, 0);
  bool outcomes_differ = false;
  for (uint64_t seed : {1, 2, 3, 4, 5}) {
    const ClinicConfig random =
        MakeClinicConfig(ProbabilitySource::kRandom, seed);
    ExpectRandomTable(random.interarrival, 4, 1, 15);
    ExpectRandomTable(random.exam_middle_age, 3, 2, 20);
    ExpectRandomTable(random.exam_elderly, 3, 2, 25);
    EXPECT_NE(random.interarrival.probabilities(),
              spec.interarrival.probabilities());
    outcomes_differ = outcomes_differ || random.interarrival.values() !=
                                             spec.interarrival.values();
  }
  EXPECT_TRUE(outcomes_differ);
}

TEST(ClinicConfigTest, RandomProbabilitiesDependOnlyOnSeed) {
  const ClinicConfig a = MakeClinicConfig(ProbabilitySource::kRandom, 5);
  const ClinicConfig b = MakeClinicConfig(ProbabilitySource::kRandom, 5);
  const ClinicConfig c = MakeClinicConfig(ProbabilitySource::kRandom, 6);
  EXPECT_EQ(a.interarrival.probabilities(), b.interarrival.probabilities());
  EXPECT_EQ(a.exam_elderly.probabilities(), b.exam_elderly.probabilities());
  EXPECT_EQ(a.interarrival.values(), b.interarrival.values());
  EXPECT_NE(a.interarrival.probabilities(), c.interarrival.probabilities());
}

TEST(ClinicSimulationDeathTest, FewerThanTwoDoctorsTerminates) {
  ClinicConfig config = FixedConfig(10, 5, 5);
  config.num_doctors = 1;
  EXPECT_DEATH(ClinicSimulation(config, 1), "two doctors");
}

TEST(ClinicSimulationTest, UncongestedClinicHasNoWaitingAndKnownIdleTime) {
  // Arrivals at 0, 10, ..., 100; nurse 2 minutes, doctor 5 minutes.
  ClinicSimulation sim(FixedConfig(10, 5, 5), 1);
  sim.Start();
  sim.Run(100);
  const ClinicStats& s = sim.stats();

  EXPECT_EQ(s.total_patients, 11);
  EXPECT_EQ(s.interarrival.count(), 11u);
  EXPECT_EQ(s.interarrival.mean(), 10.0);
  EXPECT_EQ(s.exam_time_middle_age.count(), 10u);
  EXPECT_EQ(s.exam_time_middle_age.mean(), 5.0);
  EXPECT_EQ(s.nurse_service_middle_age.mean(), 2.0);
  EXPECT_EQ(s.wait_total_all.max(), 0.0);
  EXPECT_EQ(s.balked_count, 0);

  // Nobody ever waits, so no queue ever holds anybody.
  EXPECT_EQ(s.nurse_queue.max_length, 0);
  EXPECT_EQ(s.doctor_a_queue.max_length, 0);
  EXPECT_EQ(s.doctor_b_queue.max_length, 0);
  EXPECT_EQ(s.nurse_queue.ProbabilityOfWaiting(), 0.0);
  EXPECT_EQ(s.doctor_a_queue.ProbabilityOfWaiting(), 0.0);

  // Nurse busy 10 x 2 of 100 minutes, doctor A 10 x 5, doctor B never.
  EXPECT_NEAR(s.nurse_idle.GetAverage(100), 0.8, 1e-12);
  EXPECT_NEAR(s.doctor_idle[0].GetAverage(100), 0.5, 1e-12);
  EXPECT_NEAR(s.doctor_idle[1].GetAverage(100), 1.0, 1e-12);
}

TEST(ClinicSimulationTest, ServersAreIdleBeforeTheFirstPatientArrives) {
  ClinicSimulation sim(FixedConfig(10, 5, 5), 1);
  sim.ScheduleArrival(5.0, PatientType::kMiddleAge);
  sim.Run(20);
  const ClinicStats& s = sim.stats();
  // Nurse busy [5, 7), doctor A busy [7, 12).
  EXPECT_NEAR(s.nurse_idle.GetAverage(20), 0.9, 1e-12);
  EXPECT_NEAR(s.doctor_idle[0].GetAverage(20), 0.75, 1e-12);
  EXPECT_NEAR(s.doctor_idle[1].GetAverage(20), 1.0, 1e-12);
}

TEST(ClinicSimulationTest, ArrivalAtTheInstantTheNurseFinishesDoesNotQueue) {
  ClinicSimulation sim(FixedConfig(10, 5, 5), 1);
  sim.ScheduleArrival(0.0, PatientType::kMiddleAge);
  sim.ScheduleArrival(2.0, PatientType::kMiddleAge);
  sim.Run(20);
  EXPECT_EQ(sim.stats().nurse_queue.max_length, 0);
  EXPECT_EQ(sim.stats().wait_nurse_middle_age.max(), 0.0);
}

TEST(ClinicSimulationTest, ElderlyPatientsHavePriorityAtTheNurse) {
  ClinicSimulation sim(FixedConfig(10, 5, 5), 1);
  sim.ScheduleArrival(0.0, PatientType::kMiddleAge);  // M1: nurse [0, 2).
  sim.ScheduleArrival(1.0, PatientType::kMiddleAge);  // M2 queues first.
  sim.ScheduleArrival(1.0, PatientType::kElderly);    // E1 queues second.
  sim.Run(30);
  const ClinicStats& s = sim.stats();

  // At t = 2 the nurse takes E1 ([2, 6)), then M2 ([6, 8)).
  EXPECT_EQ(s.wait_nurse_elderly.count(), 1u);
  EXPECT_NEAR(s.wait_nurse_elderly.mean(), 1.0, 1e-12);
  EXPECT_EQ(s.wait_nurse_middle_age.count(), 2u);
  EXPECT_NEAR(s.wait_nurse_middle_age.mean(), 2.5, 1e-12);  // (0 + 5) / 2.
  EXPECT_EQ(s.nurse_queue.max_length, 2);
  // Three patients left the nurse queue, two of them after waiting.
  EXPECT_NEAR(s.nurse_queue.ProbabilityOfWaiting(), 2.0 / 3.0, 1e-12);
}

TEST(ClinicSimulationTest, SecondDoctorTakesElderlyBeforeMiddleAgePatients) {
  ClinicConfig config = FixedConfig(10, 20, 30);
  ClinicSimulation sim(config, 1);
  sim.ScheduleArrival(0.0, PatientType::kMiddleAge);  // M1: doctor A [2, 22).
  sim.ScheduleArrival(0.0, PatientType::kElderly);    // E0: doctor B [6, 36).
  sim.ScheduleArrival(3.0, PatientType::kMiddleAge);  // M2: waits from 8.
  sim.ScheduleArrival(3.0, PatientType::kMiddleAge);  // M3: waits from 10.
  sim.ScheduleArrival(9.0, PatientType::kElderly);    // E1: waits from 14.
  sim.Run(45);
  const ClinicStats& s = sim.stats();

  // At t = 22 doctor A takes M2 (waited 14). At t = 36 doctor B is free with
  // E1 (waiting since 14) and M3 (waiting since 10) queued: it must take E1
  // (waited 22). Doctor A takes M3 at t = 42 (waited 32).
  EXPECT_EQ(s.wait_doctor_middle_age.count(), 3u);
  EXPECT_NEAR(s.wait_doctor_middle_age.mean(), 46.0 / 3.0, 1e-12);
  EXPECT_EQ(s.wait_doctor_elderly.count(), 2u);
  EXPECT_NEAR(s.wait_doctor_elderly.mean(), 11.0, 1e-12);
  EXPECT_EQ(s.doctor_a_queue.max_length, 2);
  EXPECT_EQ(s.doctor_b_queue.max_length, 1);
}

TEST(ClinicSimulationTest, SecondDoctorHelpsWithMiddleAgePatients) {
  // Middle-age arrivals every 3 minutes, 2-minute nurse, 10-minute exams.
  // Doctor A takes P1 [2, 12) and doctor B takes P2 [5, 15); P3 and P4 wait
  // 4 minutes each. P3, P4, P5, P6 and P7 are all queued at t = 20.
  ClinicSimulation sim(FixedConfig(3, 10, 10), 1);
  sim.Start();
  sim.Run(20);
  const ClinicStats& s = sim.stats();

  EXPECT_EQ(s.wait_doctor_middle_age.count(), 4u);
  EXPECT_NEAR(s.wait_doctor_middle_age.mean(), 2.0, 1e-12);  // 0, 0, 4, 4.
  EXPECT_EQ(s.doctor_a_queue.max_length, 3);
  EXPECT_NEAR(s.doctor_a_queue.ProbabilityOfWaiting(), 0.5, 1e-12);
  EXPECT_LT(s.doctor_idle[1].GetAverage(20), 1.0);
}

TEST(ClinicSimulationTest, ElderlyPatientsAreExaminedByDoctorBOnly) {
  ClinicConfig config = FixedConfig(10, 5, 7);
  config.middle_age_probability = 0.0;
  ClinicSimulation sim(config, 1);
  sim.Start();
  sim.Run(100);
  const ClinicStats& s = sim.stats();

  EXPECT_EQ(s.exam_time_middle_age.count(), 0u);
  EXPECT_EQ(s.exam_time_elderly.count(), 10u);
  EXPECT_EQ(s.exam_time_elderly.mean(), 7.0);
  EXPECT_EQ(s.nurse_service_elderly.mean(), 4.0);
  EXPECT_NEAR(s.doctor_idle[0].GetAverage(100), 1.0, 1e-12);
  // Doctor B: 9 full exams of 7 minutes plus [94, 100) of the tenth.
  EXPECT_NEAR(s.doctor_idle[1].GetAverage(100), 1.0 - 69.0 / 100.0, 1e-12);
  // Nurse: 10 services of 4 minutes inside [0, 100].
  EXPECT_NEAR(s.nurse_idle.GetAverage(100), 0.6, 1e-12);
}

TEST(ClinicSimulationTest, ExtraDoctorReducesWaiting) {
  ClinicConfig two = FixedConfig(3, 10, 10);
  ClinicConfig three = two;
  three.num_doctors = 3;
  ClinicSimulation sim2(two, 1);
  ClinicSimulation sim3(three, 1);
  sim2.Start();
  sim3.Start();
  sim2.Run(20);
  sim3.Run(20);

  // With a third doctor P1..P6 start exams after waiting 0, 0, 0, 1, 1, 1.
  const ClinicStats& s = sim3.stats();
  ASSERT_EQ(s.doctor_idle.size(), 3u);
  EXPECT_EQ(s.wait_doctor_middle_age.count(), 6u);
  EXPECT_NEAR(s.wait_doctor_middle_age.mean(), 0.5, 1e-12);
  EXPECT_LT(s.wait_doctor_middle_age.mean(),
            sim2.stats().wait_doctor_middle_age.mean());
}

TEST(ClinicSimulationTest, WaitingTimeThatCountsForBalkingExcludesService) {
  // Arrivals every minute, 2-minute nurse, 21-minute exams, everyone who
  // waits more than 20 minutes leaves. P3 arrives at 2, waits 2 minutes for
  // the nurse and 17 for a doctor: 19 minutes in queues, although 21 minutes
  // pass between its arrival and the start of its exam. It must not leave.
  ClinicConfig config = FixedConfig(1, 21, 21);
  config.balk_probability = 1.0;
  ClinicSimulation sim(config, 1);
  sim.Start();
  sim.Run(24);
  const ClinicStats& s = sim.stats();

  EXPECT_EQ(s.balked_count, 0);
  EXPECT_EQ(s.exam_time_middle_age.count(), 3u);  // P1 at 2, P2 at 4, P3 at 23.
}

TEST(ClinicSimulationTest, NobodyServedAfterWaitingMoreThanTheThreshold) {
  ClinicConfig config = FixedConfig(1, 21, 21);
  config.balk_probability = 1.0;
  ClinicSimulation sim(config, 1);
  sim.Start();
  sim.Run(200);
  const ClinicStats& s = sim.stats();

  EXPECT_GT(s.balked_count, 0);
  EXPECT_LE(s.wait_total_middle_age.max(), 20.0);
  EXPECT_LE(s.wait_nurse_middle_age.max(), 20.0);
  EXPECT_LE(s.wait_doctor_middle_age.max(), 20.0);
}

TEST(ClinicSimulationTest, WithoutBalkingWaitsExceedTheThreshold) {
  ClinicConfig config = FixedConfig(1, 21, 21);
  ClinicSimulation sim(config, 1);
  sim.Start();
  sim.Run(200);
  EXPECT_EQ(sim.stats().balked_count, 0);
  EXPECT_GT(sim.stats().wait_total_middle_age.max(), 20.0);
}

TEST(ClinicSimulationTest, ElderlyPatientsNeverBalk) {
  ClinicConfig config = FixedConfig(1, 5, 5);
  config.middle_age_probability = 0.0;
  config.balk_probability = 1.0;
  ClinicSimulation sim(config, 1);
  sim.Start();
  sim.Run(200);
  EXPECT_EQ(sim.stats().balked_count, 0);
  EXPECT_GT(sim.stats().wait_nurse_elderly.max(), 20.0);
}

TEST(ClinicSimulationTest, BalkingFrequencyMatchesProbability) {
  // A 30-minute nurse visit holds M0, so M1 (arriving at 1) waits past the
  // 20-minute threshold at t = 21 and then leaves with probability 0.2.
  ClinicConfig config = FixedConfig(10, 5, 5);
  config.nurse_service_middle_age = Constant(30.0);
  config.balk_probability = 0.2;
  const int trials = 4000;
  int balked = 0;
  for (int seed = 0; seed < trials; ++seed) {
    ClinicSimulation sim(config, static_cast<uint64_t>(seed));
    sim.ScheduleArrival(0.0, PatientType::kMiddleAge);
    sim.ScheduleArrival(1.0, PatientType::kMiddleAge);
    sim.Run(25);
    balked += sim.stats().balked_count;
  }
  // Standard error is sqrt(0.2 * 0.8 / 4000) = 0.0063.
  EXPECT_NEAR(static_cast<double>(balked) / trials, 0.2, 0.032);
}

TEST(ClinicSimulationTest, SameSeedGivesIdenticalRuns) {
  const ClinicConfig config =
      MakeClinicConfig(ProbabilitySource::kSpecification, 0);
  ClinicSimulation a(config, 77);
  ClinicSimulation b(config, 77);
  a.Start();
  b.Start();
  a.Run(480);
  b.Run(480);
  EXPECT_EQ(a.stats().total_patients, b.stats().total_patients);
  EXPECT_EQ(a.stats().wait_total_all.mean(), b.stats().wait_total_all.mean());
}

// The sampled inter-arrival, nurse and examination times must reproduce the
// theoretical means of their tables, and the patient mix must be 70/30.
void ExpectSamplesMatchTables(const ClinicConfig& config, uint64_t seed) {
  ClinicSimulation sim(config, seed);
  sim.Start();
  sim.Run(40000);
  const ClinicStats& s = sim.stats();

  const auto expect_near_theory = [](const core::WelfordSum& observed,
                                     const DiscreteDistribution& table,
                                     const char* name) {
    ASSERT_GT(observed.count(), 300u) << name;
    const double tolerance =
        5.0 * std::sqrt(table.theoretical_variance() / observed.count());
    EXPECT_NEAR(observed.mean(), table.theoretical_mean(), tolerance) << name;
  };
  expect_near_theory(s.interarrival, config.interarrival, "interarrival");
  expect_near_theory(s.exam_time_middle_age, config.exam_middle_age,
                     "exam_middle_age");
  expect_near_theory(s.exam_time_elderly, config.exam_elderly, "exam_elderly");
  EXPECT_EQ(s.nurse_service_middle_age.mean(), 2.0);
  EXPECT_EQ(s.nurse_service_elderly.mean(), 4.0);

  const double middle = static_cast<double>(s.nurse_service_middle_age.count());
  const double all =
      middle + static_cast<double>(s.nurse_service_elderly.count());
  EXPECT_NEAR(middle / all, 0.7, 5.0 * std::sqrt(0.7 * 0.3 / all));
}

TEST(ClinicSimulationTest, SpecificationSamplesMatchTheoreticalMeans) {
  ExpectSamplesMatchTables(
      MakeClinicConfig(ProbabilitySource::kSpecification, 0), 11);
}

TEST(ClinicSimulationTest, RandomSamplesMatchTheirOwnTheoreticalMeans) {
  for (uint64_t seed : {1, 2, 3}) {
    SCOPED_TRACE(seed);
    ExpectSamplesMatchTables(MakeClinicConfig(ProbabilitySource::kRandom, seed),
                             seed + 100);
  }
}

TEST(ClinicExperimentTest, ReplicationsAreReproducibleAndCounted) {
  const ClinicConfig config =
      MakeClinicConfig(ProbabilitySource::kSpecification, 0);
  const ClinicAggregate a = ClinicExperiment(config, 5).Run(20, 480);
  const ClinicAggregate b = ClinicExperiment(config, 5).Run(20, 480);
  EXPECT_EQ(a.total_patients.count(), 20u);
  EXPECT_EQ(a.idle_doctor.size(), 2u);
  EXPECT_EQ(a.wait_total_all.mean(), b.wait_total_all.mean());
  EXPECT_GT(a.total_patients.variance(), 0.0);
}

TEST(ClinicExperimentTest, PerRunWaitsMatchTheAggregate) {
  const ClinicConfig config =
      MakeClinicConfig(ProbabilitySource::kSpecification, 0);
  const ClinicAggregate a = ClinicExperiment(config, 5).Run(20, 480);
  ASSERT_EQ(a.run_wait_total_all.size(), a.wait_total_all.count());
  double sum = 0.0;
  for (double wait : a.run_wait_total_all) {
    sum += wait;
  }
  EXPECT_NEAR(sum / static_cast<double>(a.run_wait_total_all.size()),
              a.wait_total_all.mean(), 1e-9);
}

TEST(ClinicExperimentTest, MeasuresStayInTheirRanges) {
  for (ProbabilitySource source :
       {ProbabilitySource::kSpecification, ProbabilitySource::kRandom}) {
    const ClinicConfig config = MakeClinicConfig(source, 9);
    const ClinicAggregate a = ClinicExperiment(config, 5).Run(30, 480);
    for (const core::WelfordSum* fraction :
         {&a.probability_wait_nurse, &a.probability_wait_doctor_a,
          &a.probability_wait_doctor_b, &a.idle_nurse, &a.idle_doctor[0],
          &a.idle_doctor[1]}) {
      EXPECT_GE(fraction->mean(), 0.0);
      EXPECT_LE(fraction->mean(), 1.0);
    }
    EXPECT_GE(a.wait_total_all.mean(), 0.0);
  }
}

TEST(ClinicExperimentTest, SpecificationUtilisationMatchesOfferedLoad) {
  // Utilisation law: nurse busy fraction = (mean nurse work per patient) /
  // (mean inter-arrival time) = (0.7 * 2 + 0.3 * 4) / 6.65 = 0.391. Both
  // doctors together carry (0.7 * 7.8 + 0.3 * 10.9) / 6.65 = 1.313 busy
  // doctors, less a little for patients who balk before their examination.
  const ClinicConfig config =
      MakeClinicConfig(ProbabilitySource::kSpecification, 0);
  const ClinicAggregate a = ClinicExperiment(config, 1000).Run(200, 480);

  EXPECT_NEAR(a.idle_nurse.mean(), 1.0 - 2.6 / 6.65, 0.02);
  const double idle_doctors = a.idle_doctor[0].mean() + a.idle_doctor[1].mean();
  EXPECT_NEAR(idle_doctors, 2.0 - 8.73 / 6.65, 0.06);
}

TEST(ClinicExperimentTest, SpecificationSampledMeansMatchTheory) {
  const ClinicConfig config =
      MakeClinicConfig(ProbabilitySource::kSpecification, 0);
  const ClinicAggregate a = ClinicExperiment(config, 2000).Run(100, 480);
  EXPECT_NEAR(a.interarrival.mean(), 6.65, 0.15);
  EXPECT_NEAR(a.exam_time_middle_age.mean(), 7.8, 0.15);
  EXPECT_NEAR(a.exam_time_elderly.mean(), 10.9, 0.3);
}

TEST(ClinicExperimentTest, ThirdDoctorLowersAverageWaitingTime) {
  ClinicConfig two = MakeClinicConfig(ProbabilitySource::kSpecification, 0);
  ClinicConfig three = two;
  three.num_doctors = 3;
  const ClinicAggregate a = ClinicExperiment(two, 300).Run(100, 480);
  const ClinicAggregate b = ClinicExperiment(three, 300).Run(100, 480);
  ASSERT_EQ(b.idle_doctor.size(), 3u);
  EXPECT_LT(b.wait_total_all.mean(), a.wait_total_all.mean());
  EXPECT_LT(b.wait_doctor_middle_age.mean(), a.wait_doctor_middle_age.mean());
}

}  // namespace
}  // namespace clinic
