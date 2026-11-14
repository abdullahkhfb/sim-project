#include "gui/store_view.h"

#include <algorithm>
#include <cstring>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "io/csv_export.h"

namespace gui {

namespace {

constexpr float kSettingsWidth = 400.0f;
constexpr int kMaxReplications = 5000;
constexpr int kMaxRunDays = 3650;
constexpr int kMaxReviewPeriod = 30;

const char* const kSourceNames[] = {"Project specification",
                                    "Random (RNG) tables"};

uint64_t NewTableSeed() {
  std::random_device device;
  return device() % 1000000u;
}

std::string PolicyText(const store::StorePolicy& policy) {
  return "N = " + std::to_string(policy.review_period_n) +
         ", mA = " + std::to_string(policy.order_up_to_a) +
         ", mB = " + std::to_string(policy.order_up_to_b);
}

}  // namespace

StoreView::StoreView()
    : base_(
          store::MakeStoreConfig(core::ProbabilitySource::kSpecification, 0)) {
  std::strncpy(export_path_.data(), "store_results.csv",
               export_path_.size() - 1);
  Generate(core::ProbabilitySource::kSpecification, 0);
}

void StoreView::Generate(core::ProbabilitySource source, uint64_t table_seed) {
  base_ = store::MakeStoreConfig(source, table_seed);
  demand_a_ = TableEditor::From(base_.demand_a);
  demand_b_ = TableEditor::From(base_.demand_b);
  lead_time_ = TableEditor::From(base_.lead_time);
  review_period_ = base_.policy.review_period_n;
  order_up_to_a_ = base_.policy.order_up_to_a;
  order_up_to_b_ = base_.policy.order_up_to_b;
  source_index_ = source == core::ProbabilitySource::kSpecification ? 0 : 1;
  edited_ = false;
}

bool StoreView::TablesValid() const {
  return demand_a_.IsValid() && demand_b_.IsValid() && lead_time_.IsValid();
}

store::StoreConfig StoreView::BuildConfig() const {
  store::StoreConfig config = base_;
  config.demand_a = demand_a_.ToDistribution();
  config.demand_b = demand_b_.ToDistribution();
  config.lead_time = lead_time_.ToDistribution();
  config.policy = {review_period_, order_up_to_a_, order_up_to_b_};
  return config;
}

bool StoreView::StartRun() {
  if (job_.active() || !TablesValid()) {
    return false;
  }
  study::StoreStudySettings settings(BuildConfig());
  settings.base_seed = static_cast<uint64_t>(base_seed_);
  settings.replications = replications_;
  settings.sweep_replications = sweep_replications_;
  settings.run_days = run_days_;
  settings.max_review_period = max_review_period_;
  status_.clear();
  return job_.Start(
      [settings = std::move(settings)](const study::ProgressCallback& report) {
        return study::RunStoreStudy(settings, report);
      });
}

void StoreView::Collect() {
  if (std::optional<study::StoreStudy> result = job_.TakeResult()) {
    study_ = std::move(result);
  }
}

void StoreView::Wait() {
  job_.Wait();
  Collect();
}

void StoreView::Draw() {
  Collect();
  ImGui::BeginChild("store_settings", ImVec2(kSettingsWidth, 0.0f),
                    ImGuiChildFlags_Borders);
  DrawSettings();
  ImGui::EndChild();
  ImGui::SameLine();
  ImGui::BeginChild("store_results", ImVec2(0.0f, 0.0f),
                    ImGuiChildFlags_Borders);
  DrawResults();
  ImGui::EndChild();
}

void StoreView::DrawSettings() {
  ImGui::SeparatorText("Probability tables");
  int source = source_index_;
  for (int i = 0; i < 2; ++i) {
    if (ImGui::RadioButton(kSourceNames[i], &source, i)) {
      Generate(i == 0 ? core::ProbabilitySource::kSpecification
                      : core::ProbabilitySource::kRandom,
               static_cast<uint64_t>(std::max(table_seed_, 0)));
    }
  }
  if (source_index_ == 1) {
    ImGui::SetNextItemWidth(140.0f);
    if (ImGui::InputInt("Table seed", &table_seed_)) {
      Generate(core::ProbabilitySource::kRandom,
               static_cast<uint64_t>(std::max(table_seed_, 0)));
    }
    ImGui::SameLine();
    if (ImGui::Button("Randomize")) {
      table_seed_ = static_cast<int>(NewTableSeed());
      Generate(core::ProbabilitySource::kRandom,
               static_cast<uint64_t>(table_seed_));
    }
  }
  if (edited_) {
    ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "Tables edited by hand");
  }

  bool changed = false;
  changed |= DrawTableEditor("Daily demand, product A (units)", &demand_a_);
  changed |= DrawTableEditor("Daily demand, product B (units)", &demand_b_);
  changed |= DrawTableEditor("Lead time (days)", &lead_time_);
  edited_ |= changed;

  ImGui::SeparatorText("Baseline policy");
  ImGui::InputInt("Review period N (days)", &review_period_);
  review_period_ = std::clamp(review_period_, 1, kMaxReviewPeriod);
  ImGui::InputInt("Order up to mA", &order_up_to_a_, 10, 50);
  order_up_to_a_ = std::clamp(order_up_to_a_, 0, base_.capacity_cubic_feet);
  ImGui::InputInt("Order up to mB", &order_up_to_b_, 5, 10);
  order_up_to_b_ = std::clamp(order_up_to_b_, 0, base_.capacity_cubic_feet / 4);

  ImGui::SeparatorText("Experiment");
  ImGui::InputInt("Replications", &replications_, 10, 100);
  replications_ = std::clamp(replications_, 1, kMaxReplications);
  ImGui::InputInt("Replications per sweep point", &sweep_replications_, 10, 50);
  sweep_replications_ = std::clamp(sweep_replications_, 1, kMaxReplications);
  ImGui::InputInt("Run length (days)", &run_days_, 5, 30);
  run_days_ = std::clamp(run_days_, 1, kMaxRunDays);
  ImGui::InputInt("Largest review period to test", &max_review_period_);
  max_review_period_ = std::clamp(max_review_period_, 1, kMaxReviewPeriod);
  ImGui::InputInt("Simulation seed", &base_seed_);

  const bool valid = TablesValid();
  ImGui::BeginDisabled(!valid || job_.active());
  if (ImGui::Button("Run simulation", ImVec2(-1.0f, 0.0f))) {
    StartRun();
  }
  ImGui::EndDisabled();
  if (!valid) {
    ImGui::TextColored(ImVec4(0.95f, 0.4f, 0.35f, 1.0f),
                       "Every table must sum to 1.");
  }
}

void StoreView::DrawResults() {
  if (job_.active()) {
    DrawProgress(job_.progress(), "Running baseline and policy sweeps...");
  }
  if (!study_) {
    ImGui::TextDisabled("Choose the tables and press Run simulation.");
    return;
  }
  const study::StoreStudy& study = *study_;
  ImGui::Text("Baseline %s: %d replications of %d days, mean +/- 95%% CI",
              PolicyText(study.settings.config.policy).c_str(),
              study.settings.replications, study.settings.run_days);

  ImGui::SetNextItemWidth(260.0f);
  ImGui::InputText("##export_path", export_path_.data(), export_path_.size());
  ImGui::SameLine();
  if (ImGui::Button("Export CSV")) {
    status_ = io::SaveStoreCsv(export_path_.data(), study)
                  ? std::string("Saved ") + export_path_.data() +
                        " and its _sweeps file"
                  : std::string("Could not write ") + export_path_.data();
  }
  if (!status_.empty()) {
    ImGui::SameLine();
    ImGui::TextUnformatted(status_.c_str());
  }

  ImGui::SetNextItemOpen(true, ImGuiCond_Once);
  if (ImGui::CollapsingHeader("Questions 1-2: inventory and profit")) {
    DrawMeasureTable("store_measures", study::StoreMeasures(study));
  }
  ImGui::SetNextItemOpen(true, ImGuiCond_Once);
  if (ImGui::CollapsingHeader("Questions 3-4: theory vs experiment")) {
    DrawTheoryTable("store_theory", study::StoreTheoryRows(study));
  }
  ImGui::SetNextItemOpen(true, ImGuiCond_Once);
  if (ImGui::CollapsingHeader("Questions 5-6: best policy")) {
    const store::SweepPoint& period =
        study::BestPoint(study.review_period_points);
    ImGui::Text("Best review period: N = %d (mean profit %.0f +/- %.0f LE)",
                period.policy.review_period_n, period.mean_profit,
                period.ci95_profit);
    const store::SweepPoint& levels =
        study::BestPoint(study.order_level_points);
    ImGui::Text("Best order-up-to levels: %s (mean profit %.0f +/- %.0f LE)",
                PolicyText(levels.policy).c_str(), levels.mean_profit,
                levels.ci95_profit);
    ImGui::Text("Baseline policy with the same replications: %.0f +/- %.0f LE",
                study.baseline_point.mean_profit,
                study.baseline_point.ci95_profit);
  }
  ImGui::SetNextItemOpen(true, ImGuiCond_Once);
  if (ImGui::CollapsingHeader("Charts")) {
    DrawCharts(study);
  }
}

void StoreView::DrawCharts(const study::StoreStudy& study) {
  DrawReviewPeriodPlot("Profit by review period", study.review_period_points,
                       study::BestPoint(study.review_period_points));
  DrawProfitHeatmap("Profit by order-up-to levels", study.order_level_points,
                    study.settings.order_levels_a,
                    study.settings.order_levels_b);
  DrawHistogram("Net profit per replication (baseline)",
                study.baseline.run_profit, "profit (LE)");
}

}  // namespace gui
