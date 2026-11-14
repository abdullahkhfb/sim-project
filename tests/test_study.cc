#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

#include "clinic/clinic_config.h"
#include "core/discrete_distribution.h"
#include "store/store_config.h"
#include "study/clinic_study.h"
#include "study/store_study.h"

namespace {

using core::ProbabilitySource;

study::ClinicStudySettings SmallClinicSettings() {
  study::ClinicStudySettings settings(
      clinic::MakeClinicConfig(ProbabilitySource::kSpecification, 0));
  settings.replications = 6;
  return settings;
}

study::StoreStudySettings SmallStoreSettings() {
  study::StoreStudySettings settings(
      store::MakeStoreConfig(ProbabilitySource::kSpecification, 0));
  settings.replications = 4;
  settings.sweep_replications = 3;
  settings.run_days = 40;
  settings.max_review_period = 3;
  settings.order_levels_a = {40, 100};
  settings.order_levels_b = {10, 20, 30};
  return settings;
}

TEST(ClinicStudyTest, RunsTwoAndThreeDoctorsAndReportsProgress) {
  std::vector<double> progress;
  const study::ClinicStudy study = study::RunClinicStudy(
      SmallClinicSettings(), [&](double f) { progress.push_back(f); });
  EXPECT_EQ(study.two_doctors.idle_doctor.size(), 2u);
  EXPECT_EQ(study.three_doctors.idle_doctor.size(), 3u);
  EXPECT_EQ(study.two_doctors.total_patients.count(), 6u);
  ASSERT_FALSE(progress.empty());
  EXPECT_EQ(progress.front(), 0.0);
  EXPECT_EQ(progress.back(), 1.0);
  EXPECT_TRUE(std::is_sorted(progress.begin(), progress.end()));
}

TEST(ClinicStudyTest, MeasuresAreTakenFromTheTwoDoctorRun) {
  const study::ClinicStudy study =
      study::RunClinicStudy(SmallClinicSettings(), nullptr);
  const std::vector<study::Measure> measures = study::ClinicMeasures(study);
  EXPECT_EQ(measures.size(), 19u);
  for (const study::Measure& m : measures) {
    if (m.name == "all queues, all patients") {
      EXPECT_EQ(m.value.mean(), study.two_doctors.wait_total_all.mean());
    }
    if (m.section.rfind("5.", 0) == 0 && m.name == "nurse") {
      EXPECT_DOUBLE_EQ(m.scale, 100.0);
    }
  }
}

TEST(ClinicStudyTest, TheoryRowsUseTheConfiguredTables) {
  const study::ClinicStudy study =
      study::RunClinicStudy(SmallClinicSettings(), nullptr);
  const std::vector<study::TheoryRow> rows = study::ClinicTheoryRows(study);
  ASSERT_EQ(rows.size(), 5u);
  EXPECT_DOUBLE_EQ(rows.back().theoretical,
                   study.settings.config.interarrival.theoretical_mean());
}

TEST(ClinicStudyTest, ComparisonPairsTwoWithThreeDoctors) {
  const study::ClinicStudy study =
      study::RunClinicStudy(SmallClinicSettings(), nullptr);
  const std::vector<study::Comparison> rows =
      study::ClinicDoctorComparison(study);
  ASSERT_EQ(rows.size(), 5u);
  EXPECT_EQ(rows.back().before, study.two_doctors.wait_total_all.mean());
  EXPECT_EQ(rows.back().after, study.three_doctors.wait_total_all.mean());
}

TEST(StoreStudyTest, SweepsCoverEveryPointInOrder) {
  std::vector<double> progress;
  const study::StoreStudy study = study::RunStoreStudy(
      SmallStoreSettings(), [&](double f) { progress.push_back(f); });
  ASSERT_EQ(study.review_period_points.size(), 3u);
  for (std::size_t i = 0; i < 3; ++i) {
    EXPECT_EQ(study.review_period_points[i].policy.review_period_n,
              static_cast<int>(i) + 1);
    EXPECT_EQ(study.review_period_points[i].policy.order_up_to_a, 160);
  }
  ASSERT_EQ(study.order_level_points.size(), 6u);
  EXPECT_EQ(study.order_level_points[0].policy.order_up_to_a, 40);
  EXPECT_EQ(study.order_level_points[2].policy.order_up_to_b, 30);
  EXPECT_EQ(study.order_level_points[3].policy.order_up_to_a, 100);
  EXPECT_EQ(study.order_level_points[3].policy.order_up_to_b, 10);
  EXPECT_EQ(progress.back(), 1.0);
  EXPECT_TRUE(std::is_sorted(progress.begin(), progress.end()));
}

TEST(StoreStudyTest, SweepPointsEqualDirectExperimentRuns) {
  const study::StoreStudySettings settings = SmallStoreSettings();
  const study::StoreStudy study = study::RunStoreStudy(settings, nullptr);
  const store::StoreExperiment experiment(settings.config, settings.base_seed);
  const store::SweepPoint direct =
      experiment
          .RunSweep({settings.config.policy.review_period_n}, {100}, {20},
                    settings.sweep_replications, settings.run_days)
          .front();
  EXPECT_EQ(study.order_level_points[4].mean_profit, direct.mean_profit);
  EXPECT_EQ(study.order_level_points[4].ci95_profit, direct.ci95_profit);
}

TEST(StoreStudyTest, BaselineUsesTheFullReplicationCount) {
  const study::StoreStudy study =
      study::RunStoreStudy(SmallStoreSettings(), nullptr);
  EXPECT_EQ(study.baseline.profit.count(), 4u);
  EXPECT_EQ(study.baseline.run_profit.size(), 4u);
  EXPECT_EQ(study.baseline_point.policy.review_period_n, 4);
}

TEST(StoreStudyTest, BestPointPrefersHigherProfitThenSmallerStock) {
  const store::SweepPoint low{{4, 160, 40}, 100.0, 1.0};
  const store::SweepPoint high{{4, 100, 40}, 200.0, 1.0};
  const store::SweepPoint tie_small{{4, 40, 10}, 200.0, 1.0};
  EXPECT_TRUE(study::MoreProfitable(high, low));
  EXPECT_FALSE(study::MoreProfitable(low, high));
  EXPECT_TRUE(study::MoreProfitable(tie_small, high));
  EXPECT_EQ(study::BestPoint({low, high, tie_small}).policy.order_up_to_a, 40);
  EXPECT_EQ(study::BestPoint({high, low}).policy.order_up_to_a, 100);
}

TEST(StoreStudyTest, MeasuresAndTheoryRowsCoverTheQuestions) {
  const study::StoreStudy study =
      study::RunStoreStudy(SmallStoreSettings(), nullptr);
  const std::vector<study::Measure> measures = study::StoreMeasures(study);
  ASSERT_EQ(measures.size(), 6u);
  EXPECT_DOUBLE_EQ(measures[3].value.mean() * measures[3].scale,
                   study.baseline.profit.mean() / 40.0);
  const std::vector<study::TheoryRow> rows = study::StoreTheoryRows(study);
  ASSERT_EQ(rows.size(), 3u);
  EXPECT_DOUBLE_EQ(rows[2].theoretical,
                   study.settings.config.lead_time.theoretical_mean());
}

}  // namespace
