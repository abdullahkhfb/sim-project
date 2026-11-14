#include <gtest/gtest.h>

#include <chrono>
#include <optional>
#include <thread>
#include <vector>

#include "clinic/clinic_config.h"
#include "core/discrete_distribution.h"
#include "gui/application.h"
#include "gui/background_job.h"
#include "gui/widgets.h"
#include "imgui.h"
#include "implot.h"
#include "store/store_config.h"

namespace {

using core::ProbabilitySource;

class GuiTest : public testing::Test {
 protected:
  void SetUp() override {
    ImGui::CreateContext();
    ImPlot::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(1600.0f, 9000.0f);
    unsigned char* pixels = nullptr;
    int width = 0;
    int height = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
  }

  void TearDown() override {
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
  }

  void DrawFrames(gui::Application& application, int frames) {
    for (int i = 0; i < frames; ++i) {
      ImGui::NewFrame();
      application.Draw();
      ImGui::Render();
    }
  }
};

TEST(TableEditorTest, ConvertsToAndFromADistribution) {
  const core::DiscreteDistribution table({1.0, 2.0}, {0.25, 0.75});
  gui::TableEditor editor = gui::TableEditor::From(table);
  EXPECT_TRUE(editor.IsValid());
  EXPECT_EQ(editor.ToDistribution().theoretical_mean(),
            table.theoretical_mean());
}

TEST(TableEditorTest, NormalizeRepairsAnInvalidTable) {
  gui::TableEditor editor{{1.0, 2.0, 3.0}, {1.0, 1.0, 2.0}};
  EXPECT_FALSE(editor.IsValid());
  editor.Normalize();
  EXPECT_TRUE(editor.IsValid());
  EXPECT_DOUBLE_EQ(editor.probabilities[2], 0.5);
}

TEST(TableEditorTest, NormalizeLeavesAZeroTableAlone) {
  gui::TableEditor editor{{1.0, 2.0}, {0.0, 0.0}};
  editor.Normalize();
  EXPECT_FALSE(editor.IsValid());
  EXPECT_EQ(editor.probabilities[0], 0.0);
}

TEST(BackgroundJobTest, DeliversTheResultOnceAndRefusesASecondStart) {
  gui::BackgroundJob<int> job;
  EXPECT_FALSE(job.TakeResult().has_value());
  EXPECT_TRUE(job.Start([](const study::ProgressCallback& report) {
    report(0.5);
    return 42;
  }));
  EXPECT_TRUE(job.active());
  EXPECT_FALSE(job.Start([](const study::ProgressCallback&) { return 1; }));
  job.Wait();
  EXPECT_DOUBLE_EQ(job.progress(), 0.5);
  const std::optional<int> result = job.TakeResult();
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(*result, 42);
  EXPECT_FALSE(job.active());
  EXPECT_FALSE(job.TakeResult().has_value());
  EXPECT_TRUE(job.Start([](const study::ProgressCallback&) { return 7; }));
  job.Wait();
  EXPECT_EQ(*job.TakeResult(), 7);
}

TEST_F(GuiTest, ApplicationDrawsBothPagesBeforeAnyRun) {
  gui::Application application;
  DrawFrames(application, 3);
  application.SelectProblem(gui::Problem::kStore);
  DrawFrames(application, 3);
  EXPECT_EQ(application.problem(), gui::Problem::kStore);
}

TEST_F(GuiTest, ClinicRunProducesResultsThatTheChartsCanDraw) {
  gui::Application application;
  gui::ClinicView& view = application.clinic();
  view.set_replications(10);
  ASSERT_TRUE(view.StartRun());
  EXPECT_TRUE(view.running());
  EXPECT_FALSE(view.StartRun());
  view.Wait();
  ASSERT_TRUE(view.study().has_value());
  EXPECT_EQ(view.study()->two_doctors.total_patients.count(), 10u);
  DrawFrames(application, 3);
}

TEST_F(GuiTest, ClinicRunUsesTheGeneratedRandomTables) {
  gui::Application application;
  gui::ClinicView& view = application.clinic();
  view.Generate(ProbabilitySource::kRandom, 5);
  view.set_replications(5);
  ASSERT_TRUE(view.StartRun());
  view.Wait();
  const clinic::ClinicConfig expected =
      clinic::MakeClinicConfig(ProbabilitySource::kRandom, 5);
  EXPECT_EQ(view.study()->settings.config.interarrival.values(),
            expected.interarrival.values());
  EXPECT_EQ(view.study()->settings.config.exam_elderly.probabilities(),
            expected.exam_elderly.probabilities());
  DrawFrames(application, 2);
}

TEST_F(GuiTest, ClinicSpecificationTablesAreTheDefault) {
  gui::Application application;
  gui::ClinicView& view = application.clinic();
  view.set_replications(2);
  ASSERT_TRUE(view.StartRun());
  view.Wait();
  const clinic::ClinicConfig expected =
      clinic::MakeClinicConfig(ProbabilitySource::kSpecification, 0);
  EXPECT_EQ(view.study()->settings.config.interarrival.values(),
            expected.interarrival.values());
}

TEST_F(GuiTest, StoreRunProducesResultsThatTheChartsCanDraw) {
  gui::Application application;
  application.SelectProblem(gui::Problem::kStore);
  gui::StoreView& view = application.store();
  view.set_replications(3);
  view.set_sweep_replications(2);
  view.set_run_days(30);
  view.set_max_review_period(4);
  ASSERT_TRUE(view.StartRun());
  view.Wait();
  ASSERT_TRUE(view.study().has_value());
  EXPECT_EQ(view.study()->review_period_points.size(), 4u);
  EXPECT_EQ(view.study()->order_level_points.size(), 14u * 7u);
  DrawFrames(application, 3);
}

TEST_F(GuiTest, StoreRunUsesTheGeneratedRandomTables) {
  gui::Application application;
  gui::StoreView& view = application.store();
  view.Generate(ProbabilitySource::kRandom, 9);
  view.set_replications(2);
  view.set_sweep_replications(1);
  view.set_run_days(10);
  view.set_max_review_period(2);
  ASSERT_TRUE(view.StartRun());
  view.Wait();
  const store::StoreConfig expected =
      store::MakeStoreConfig(ProbabilitySource::kRandom, 9);
  EXPECT_EQ(view.study()->settings.config.demand_a.values(),
            expected.demand_a.values());
  EXPECT_EQ(view.study()->settings.config.lead_time.values(),
            expected.lead_time.values());
}

TEST_F(GuiTest, DestroyingAViewDuringARunWaitsForTheWorker) {
  {
    gui::Application application;
    application.clinic().set_replications(50);
    ASSERT_TRUE(application.clinic().StartRun());
  }
  SUCCEED();
}

}  // namespace
