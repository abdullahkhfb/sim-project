#include "gui/clinic_view.h"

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
constexpr int kMaxReplications = 20000;
constexpr double kZero = 0.0;
constexpr double kOne = 1.0;

const char* const kSourceNames[] = {"Project specification",
                                    "Random (RNG) tables"};

uint64_t NewTableSeed() {
  std::random_device device;
  return device() % 1000000u;
}

BarSeries Series(const std::string& name,
                 const std::vector<const core::WelfordSum*>& sums,
                 double scale = 1.0) {
  BarSeries series{name, {}, {}};
  for (const core::WelfordSum* sum : sums) {
    series.means.push_back(sum->mean() * scale);
    series.errors.push_back(sum->ConfidenceInterval95() * scale);
  }
  return series;
}

}  // namespace

ClinicView::ClinicView()
    : base_(clinic::MakeClinicConfig(core::ProbabilitySource::kSpecification,
                                     0)) {
  std::strncpy(export_path_.data(), "clinic_results.csv",
               export_path_.size() - 1);
  Generate(core::ProbabilitySource::kSpecification, 0);
}

void ClinicView::Generate(core::ProbabilitySource source, uint64_t table_seed) {
  base_ = clinic::MakeClinicConfig(source, table_seed);
  interarrival_ = TableEditor::From(base_.interarrival);
  nurse_middle_age_ = TableEditor::From(base_.nurse_service_middle_age);
  nurse_elderly_ = TableEditor::From(base_.nurse_service_elderly);
  exam_middle_age_ = TableEditor::From(base_.exam_middle_age);
  exam_elderly_ = TableEditor::From(base_.exam_elderly);
  middle_age_probability_ = base_.middle_age_probability;
  balk_probability_ = base_.balk_probability;
  balk_wait_threshold_ = base_.balk_wait_threshold;
  source_index_ = source == core::ProbabilitySource::kSpecification ? 0 : 1;
  edited_ = false;
}

bool ClinicView::TablesValid() const {
  return interarrival_.IsValid() && nurse_middle_age_.IsValid() &&
         nurse_elderly_.IsValid() && exam_middle_age_.IsValid() &&
         exam_elderly_.IsValid();
}

clinic::ClinicConfig ClinicView::BuildConfig() const {
  clinic::ClinicConfig config = base_;
  config.interarrival = interarrival_.ToDistribution();
  config.nurse_service_middle_age = nurse_middle_age_.ToDistribution();
  config.nurse_service_elderly = nurse_elderly_.ToDistribution();
  config.exam_middle_age = exam_middle_age_.ToDistribution();
  config.exam_elderly = exam_elderly_.ToDistribution();
  config.middle_age_probability = middle_age_probability_;
  config.balk_probability = balk_probability_;
  config.balk_wait_threshold = balk_wait_threshold_;
  return config;
}

bool ClinicView::StartRun() {
  if (job_.active() || !TablesValid() || replications_ < 1 ||
      run_length_ <= 0.0) {
    return false;
  }
  study::ClinicStudySettings settings(BuildConfig());
  settings.base_seed = static_cast<uint64_t>(base_seed_);
  settings.replications = replications_;
  settings.run_length = run_length_;
  status_.clear();
  return job_.Start(
      [settings = std::move(settings)](const study::ProgressCallback& report) {
        return study::RunClinicStudy(settings, report);
      });
}

void ClinicView::Collect() {
  if (std::optional<study::ClinicStudy> result = job_.TakeResult()) {
    study_ = std::move(result);
  }
}

void ClinicView::Wait() {
  job_.Wait();
  Collect();
}

void ClinicView::Draw() {
  Collect();
  ImGui::BeginChild("clinic_settings", ImVec2(kSettingsWidth, 0.0f),
                    ImGuiChildFlags_Borders);
  DrawSettings();
  ImGui::EndChild();
  ImGui::SameLine();
  ImGui::BeginChild("clinic_results", ImVec2(0.0f, 0.0f),
                    ImGuiChildFlags_Borders);
  DrawResults();
  ImGui::EndChild();
}

void ClinicView::DrawSettings() {
  ImGui::SeparatorText("Probability tables");
  int source = source_index_;
  for (int i = 0; i < 2; ++i) {
    if (ImGui::RadioButton(kSourceNames[i], &source, i)) {
      Generate(i == 0 ? core::ProbabilitySource::kSpecification
                      : core::ProbabilitySource::kRandom,
               static_cast<uint64_t>(table_seed_));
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
  changed |= DrawTableEditor("Time between arrivals (min)", &interarrival_);
  changed |= DrawTableEditor("Nurse, middle-age (min)", &nurse_middle_age_);
  changed |= DrawTableEditor("Nurse, elderly (min)", &nurse_elderly_);
  changed |=
      DrawTableEditor("Examination, middle-age (min)", &exam_middle_age_);
  changed |= DrawTableEditor("Examination, elderly (min)", &exam_elderly_);
  edited_ |= changed;

  ImGui::SeparatorText("Patients");
  ImGui::SliderScalar("P(middle-age)", ImGuiDataType_Double,
                      &middle_age_probability_, &kZero, &kOne, "%.2f");
  ImGui::SliderScalar("P(balk)", ImGuiDataType_Double, &balk_probability_,
                      &kZero, &kOne, "%.2f");
  ImGui::InputDouble("Balk after wait (min)", &balk_wait_threshold_, 1.0, 5.0,
                     "%.1f");

  ImGui::SeparatorText("Experiment");
  ImGui::InputInt("Replications", &replications_, 10, 100);
  replications_ = std::clamp(replications_, 1, kMaxReplications);
  ImGui::InputDouble("Run length (min)", &run_length_, 10.0, 60.0, "%.0f");
  run_length_ = std::max(run_length_, 1.0);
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

void ClinicView::DrawResults() {
  if (job_.active()) {
    DrawProgress(job_.progress(), "Running 2-doctor and 3-doctor studies...");
  }
  if (!study_) {
    ImGui::TextDisabled("Choose the tables and press Run simulation.");
    return;
  }
  const study::ClinicStudy& study = *study_;
  ImGui::Text("%d replications of %.0f minutes, mean +/- 95%% CI",
              study.settings.replications, study.settings.run_length);

  ImGui::SetNextItemWidth(260.0f);
  ImGui::InputText("##export_path", export_path_.data(), export_path_.size());
  ImGui::SameLine();
  if (ImGui::Button("Export CSV")) {
    status_ = io::SaveClinicCsv(export_path_.data(), study)
                  ? std::string("Saved ") + export_path_.data()
                  : std::string("Could not write ") + export_path_.data();
  }
  if (!status_.empty()) {
    ImGui::SameLine();
    ImGui::TextUnformatted(status_.c_str());
  }

  ImGui::SetNextItemOpen(true, ImGuiCond_Once);
  if (ImGui::CollapsingHeader("Questions 1-5: performance measures")) {
    DrawMeasureTable("clinic_measures", study::ClinicMeasures(study));
  }
  ImGui::SetNextItemOpen(true, ImGuiCond_Once);
  if (ImGui::CollapsingHeader("Questions 6-7: theory vs experiment")) {
    DrawTheoryTable("clinic_theory", study::ClinicTheoryRows(study));
  }
  ImGui::SetNextItemOpen(true, ImGuiCond_Once);
  if (ImGui::CollapsingHeader("Question 8: a third doctor")) {
    DrawComparisonTable("clinic_doctors", study::ClinicDoctorComparison(study),
                        "2 doctors", "3 doctors");
  }
  ImGui::SetNextItemOpen(true, ImGuiCond_Once);
  if (ImGui::CollapsingHeader("Charts")) {
    DrawCharts(study);
  }
}

void ClinicView::DrawCharts(const study::ClinicStudy& study) {
  const clinic::ClinicAggregate& a = study.two_doctors;
  const clinic::ClinicAggregate& b = study.three_doctors;

  DrawGroupedBars(
      "Average waiting time by queue", {"nurse", "doctor", "all queues"},
      {Series("middle-age",
              {&a.wait_nurse_middle_age, &a.wait_doctor_middle_age,
               &a.wait_total_middle_age}),
       Series("elderly", {&a.wait_nurse_elderly, &a.wait_doctor_elderly,
                          &a.wait_total_elderly})},
      "minutes");
  DrawGroupedBars(
      "Two doctors vs three doctors", {"middle-age", "elderly", "all patients"},
      {Series("2 doctors", {&a.wait_total_middle_age, &a.wait_total_elderly,
                            &a.wait_total_all}),
       Series("3 doctors", {&b.wait_total_middle_age, &b.wait_total_elderly,
                            &b.wait_total_all})},
      "minutes in queues");
  DrawGroupedBars(
      "Probability that a patient waits", {"nurse", "doctor A", "doctor B"},
      {Series("probability",
              {&a.probability_wait_nurse, &a.probability_wait_doctor_a,
               &a.probability_wait_doctor_b},
              100.0)},
      "percent");
  DrawGroupedBars(
      "Portion of idle time", {"nurse", "doctor A", "doctor B"},
      {Series("idle", {&a.idle_nurse, &a.idle_doctor[0], &a.idle_doctor[1]},
              100.0)},
      "percent");
  DrawGroupedBars(
      "Maximum queue length", {"nurse", "doctor A", "doctor B"},
      {Series("max length", {&a.max_queue_nurse, &a.max_queue_doctor_a,
                             &a.max_queue_doctor_b})},
      "patients");
  DrawHistogram("Mean waiting time per replication (2 doctors)",
                a.run_wait_total_all, "minutes");
}

}  // namespace gui
