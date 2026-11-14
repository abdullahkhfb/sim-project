#include "gui/widgets.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "core/theory_check.h"
#include "imgui.h"
#include "implot.h"

namespace gui {

namespace {

constexpr float kPlotHeight = 300.0f;
constexpr double kBarGroupWidth = 0.7;
const ImVec4 kGood(0.35f, 0.8f, 0.45f, 1.0f);
const ImVec4 kBad(0.95f, 0.4f, 0.35f, 1.0f);

int ToInt(std::size_t n) { return static_cast<int>(n); }

std::vector<const char*> Pointers(const std::vector<std::string>& strings) {
  std::vector<const char*> pointers;
  for (const std::string& s : strings) {
    pointers.push_back(s.c_str());
  }
  return pointers;
}

void SectionRow(const std::string& section) {
  ImGui::TableNextRow();
  ImGui::TableSetColumnIndex(0);
  ImGui::TextColored(ImVec4(0.55f, 0.75f, 1.0f, 1.0f), "%s", section.c_str());
}

}  // namespace

TableEditor TableEditor::From(const core::DiscreteDistribution& table) {
  return {table.values(), table.probabilities()};
}

bool TableEditor::IsValid() const {
  return core::DiscreteDistribution::IsValid(values, probabilities);
}

double TableEditor::ProbabilitySum() const {
  double sum = 0.0;
  for (double p : probabilities) {
    sum += p;
  }
  return sum;
}

void TableEditor::Normalize() {
  const double sum = ProbabilitySum();
  if (sum <= 0.0) {
    return;
  }
  for (double& p : probabilities) {
    p /= sum;
  }
}

core::DiscreteDistribution TableEditor::ToDistribution() const {
  return core::DiscreteDistribution(values, probabilities);
}

bool DrawTableEditor(const char* label, TableEditor* table) {
  bool changed = false;
  ImGui::PushID(label);
  ImGui::TextUnformatted(label);
  if (ImGui::BeginTable("table", 2,
                        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_SizingStretchProp)) {
    ImGui::TableSetupColumn("Outcome");
    ImGui::TableSetupColumn("Probability");
    ImGui::TableHeadersRow();
    for (std::size_t i = 0; i < table->values.size(); ++i) {
      ImGui::PushID(ToInt(i));
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::SetNextItemWidth(-1.0f);
      changed |=
          ImGui::InputDouble("##value", &table->values[i], 0.0, 0.0, "%.4g");
      ImGui::TableSetColumnIndex(1);
      ImGui::SetNextItemWidth(-1.0f);
      changed |= ImGui::InputDouble("##probability", &table->probabilities[i],
                                    0.0, 0.0, "%.4f");
      ImGui::PopID();
    }
    ImGui::EndTable();
  }

  if (ImGui::SmallButton("+ row")) {
    table->values.push_back(table->values.empty() ? 1.0
                                                  : table->values.back() + 1.0);
    table->probabilities.push_back(0.0);
    changed = true;
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("- row") && table->values.size() > 1) {
    table->values.pop_back();
    table->probabilities.pop_back();
    changed = true;
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Normalize")) {
    table->Normalize();
    changed = true;
  }
  ImGui::SameLine();
  const bool valid = table->IsValid();
  ImGui::TextColored(valid ? kGood : kBad, "sum = %.4f%s",
                     table->ProbabilitySum(), valid ? "" : "  (must be 1)");
  ImGui::PopID();
  ImGui::Spacing();
  return changed;
}

void DrawGroupedBars(const char* title, const std::vector<std::string>& groups,
                     const std::vector<BarSeries>& series,
                     const char* y_label) {
  if (!ImPlot::BeginPlot(title, ImVec2(-1.0f, kPlotHeight))) {
    return;
  }
  ImPlot::SetupAxes(nullptr, y_label, ImPlotAxisFlags_AutoFit,
                    ImPlotAxisFlags_AutoFit);
  std::vector<double> ticks;
  for (std::size_t g = 0; g < groups.size(); ++g) {
    ticks.push_back(static_cast<double>(g));
  }
  const std::vector<const char*> labels = Pointers(groups);
  ImPlot::SetupAxisTicks(ImAxis_X1, ticks.data(), ToInt(ticks.size()),
                         labels.data());
  ImPlot::SetupAxisLimits(ImAxis_X1, -0.6,
                          static_cast<double>(groups.size()) - 0.4,
                          ImPlotCond_Always);

  const double width = kBarGroupWidth / static_cast<double>(series.size());
  for (std::size_t s = 0; s < series.size(); ++s) {
    const double offset = (static_cast<double>(s) -
                           (static_cast<double>(series.size()) - 1) / 2) *
                          width;
    std::vector<double> xs;
    for (std::size_t g = 0; g < groups.size(); ++g) {
      xs.push_back(static_cast<double>(g) + offset);
    }
    const BarSeries& item = series[s];
    ImPlot::PlotBars(item.name.c_str(), xs.data(), item.means.data(),
                     ToInt(xs.size()), width * 0.9);
    ImPlot::PlotErrorBars(item.name.c_str(), xs.data(), item.means.data(),
                          item.errors.data(), ToInt(xs.size()));
  }
  ImPlot::EndPlot();
}

void DrawHistogram(const char* title, const std::vector<double>& samples,
                   const char* x_label) {
  if (!ImPlot::BeginPlot(title, ImVec2(-1.0f, kPlotHeight))) {
    return;
  }
  ImPlot::SetupAxes(x_label, "replications", ImPlotAxisFlags_AutoFit,
                    ImPlotAxisFlags_AutoFit);
  if (!samples.empty()) {
    ImPlot::PlotHistogram("replications", samples.data(), ToInt(samples.size()),
                          ImPlotBin_Sturges, 1.0, ImPlotRange(), 0);
  }
  ImPlot::EndPlot();
}

void DrawReviewPeriodPlot(const char* title,
                          const std::vector<store::SweepPoint>& points,
                          const store::SweepPoint& best) {
  if (!ImPlot::BeginPlot(title, ImVec2(-1.0f, kPlotHeight))) {
    return;
  }
  ImPlot::SetupAxes("review period N (days)", "mean profit (LE)",
                    ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
  std::vector<double> xs;
  std::vector<double> ys;
  std::vector<double> errors;
  for (const store::SweepPoint& p : points) {
    xs.push_back(p.policy.review_period_n);
    ys.push_back(p.mean_profit);
    errors.push_back(p.ci95_profit);
  }
  if (!xs.empty()) {
    ImPlot::PlotLine("profit", xs.data(), ys.data(), ToInt(xs.size()));
    ImPlot::PlotErrorBars("profit", xs.data(), ys.data(), errors.data(),
                          ToInt(xs.size()));
    const double best_x = best.policy.review_period_n;
    const double best_y = best.mean_profit;
    ImPlot::PlotScatter("best", &best_x, &best_y, 1);
  }
  ImPlot::EndPlot();
}

void DrawProfitHeatmap(const char* title,
                       const std::vector<store::SweepPoint>& points,
                       const std::vector<int>& levels_a,
                       const std::vector<int>& levels_b) {
  const int rows = ToInt(levels_a.size());
  const int cols = ToInt(levels_b.size());
  if (rows == 0 || cols == 0 ||
      points.size() != levels_a.size() * levels_b.size()) {
    return;
  }
  std::vector<double> thousands;
  for (const store::SweepPoint& p : points) {
    thousands.push_back(p.mean_profit / 1000.0);
  }
  const auto [low, high] =
      std::minmax_element(thousands.begin(), thousands.end());

  std::vector<std::string> row_names;
  std::vector<std::string> col_names;
  std::vector<double> row_ticks;
  std::vector<double> col_ticks;
  for (int r = 0; r < rows; ++r) {
    row_names.push_back(std::to_string(levels_a[static_cast<std::size_t>(r)]));
    row_ticks.push_back(rows - r - 0.5);
  }
  for (int c = 0; c < cols; ++c) {
    col_names.push_back(std::to_string(levels_b[static_cast<std::size_t>(c)]));
    col_ticks.push_back(c + 0.5);
  }
  const std::vector<const char*> row_labels = Pointers(row_names);
  const std::vector<const char*> col_labels = Pointers(col_names);

  ImPlot::PushColormap(ImPlotColormap_Viridis);
  ImPlot::ColormapScale("profit (thousand LE)", *low, *high,
                        ImVec2(80.0f, 400.0f));
  ImGui::SameLine();
  if (ImPlot::BeginPlot(title, ImVec2(-1.0f, 400.0f), ImPlotFlags_NoLegend)) {
    ImPlot::SetupAxes("mB (product B order-up-to level)",
                      "mA (product A order-up-to level)",
                      ImPlotAxisFlags_Lock | ImPlotAxisFlags_NoGridLines,
                      ImPlotAxisFlags_Lock | ImPlotAxisFlags_NoGridLines);
    ImPlot::SetupAxisTicks(ImAxis_X1, col_ticks.data(), cols,
                           col_labels.data());
    ImPlot::SetupAxisTicks(ImAxis_Y1, row_ticks.data(), rows,
                           row_labels.data());
    ImPlot::PlotHeatmap("profit", thousands.data(), rows, cols, *low, *high,
                        "%.0f", ImPlotPoint(0, 0), ImPlotPoint(cols, rows));
    ImPlot::EndPlot();
  }
  ImPlot::PopColormap();
}

void DrawMeasureTable(const char* id,
                      const std::vector<study::Measure>& measures) {
  if (!ImGui::BeginTable(id, 3,
                         ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                             ImGuiTableFlags_SizingStretchProp)) {
    return;
  }
  ImGui::TableSetupColumn("Measure", ImGuiTableColumnFlags_WidthStretch, 3.0f);
  ImGui::TableSetupColumn("Mean");
  ImGui::TableSetupColumn("95% CI (+/-)");
  ImGui::TableHeadersRow();
  std::string section;
  for (const study::Measure& m : measures) {
    if (m.section != section) {
      section = m.section;
      SectionRow(section);
    }
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::Text("  %s", m.name.c_str());
    ImGui::TableSetColumnIndex(1);
    ImGui::Text("%.3f", m.value.mean() * m.scale);
    ImGui::TableSetColumnIndex(2);
    ImGui::Text("%.3f", m.value.ConfidenceInterval95() * m.scale);
  }
  ImGui::EndTable();
}

void DrawTheoryTable(const char* id,
                     const std::vector<study::TheoryRow>& rows) {
  if (!ImGui::BeginTable(id, 5,
                         ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                             ImGuiTableFlags_SizingStretchProp)) {
    return;
  }
  ImGui::TableSetupColumn("Quantity", ImGuiTableColumnFlags_WidthStretch, 3.0f);
  ImGui::TableSetupColumn("Theoretical");
  ImGui::TableSetupColumn("Experimental");
  ImGui::TableSetupColumn("95% CI (+/-)");
  ImGui::TableSetupColumn("Match");
  ImGui::TableHeadersRow();
  for (const study::TheoryRow& row : rows) {
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::TextUnformatted(row.name.c_str());
    ImGui::TableSetColumnIndex(1);
    ImGui::Text("%.4f", row.theoretical);
    ImGui::TableSetColumnIndex(2);
    ImGui::Text("%.4f", row.experimental.mean());
    ImGui::TableSetColumnIndex(3);
    ImGui::Text("%.4f", row.experimental.ConfidenceInterval95());
    ImGui::TableSetColumnIndex(4);
    const bool match = core::MatchesTheory(row.theoretical, row.experimental);
    ImGui::TextColored(match ? kGood : kBad, match ? "yes" : "no");
  }
  ImGui::EndTable();
}

void DrawComparisonTable(const char* id,
                         const std::vector<study::Comparison>& rows,
                         const char* before_label, const char* after_label) {
  if (!ImGui::BeginTable(id, 4,
                         ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                             ImGuiTableFlags_SizingStretchProp)) {
    return;
  }
  ImGui::TableSetupColumn("Waiting time (min)",
                          ImGuiTableColumnFlags_WidthStretch, 3.0f);
  ImGui::TableSetupColumn(before_label);
  ImGui::TableSetupColumn(after_label);
  ImGui::TableSetupColumn("Change");
  ImGui::TableHeadersRow();
  for (const study::Comparison& row : rows) {
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::TextUnformatted(row.name.c_str());
    ImGui::TableSetColumnIndex(1);
    ImGui::Text("%.3f", row.before);
    ImGui::TableSetColumnIndex(2);
    ImGui::Text("%.3f", row.after);
    ImGui::TableSetColumnIndex(3);
    ImGui::Text("%+.3f", row.after - row.before);
  }
  ImGui::EndTable();
}

void DrawProgress(double fraction, const char* label) {
  ImGui::ProgressBar(static_cast<float>(fraction), ImVec2(-1.0f, 0.0f));
  ImGui::TextUnformatted(label);
}

}  // namespace gui
