// Reusable ImGui and ImPlot widgets for the study views.

#ifndef MODSIM_GUI_WIDGETS_H_
#define MODSIM_GUI_WIDGETS_H_

#include <string>
#include <vector>

#include "core/discrete_distribution.h"
#include "store/store_experiment.h"
#include "study/measures.h"

namespace gui {

// An outcome/probability table being edited by the user. Unlike
// DiscreteDistribution it may be invalid while it is being typed.
struct TableEditor {
  static TableEditor From(const core::DiscreteDistribution& table);

  bool IsValid() const;
  double ProbabilitySum() const;

  // Divides every probability by their sum. Does nothing if the sum is 0.
  void Normalize();

  // Requires IsValid().
  core::DiscreteDistribution ToDistribution() const;

  std::vector<double> values;
  std::vector<double> probabilities;
};

// Draws the table with editable cells and row buttons. Returns true if the
// user changed it.
bool DrawTableEditor(const char* label, TableEditor* table);

// A series of bars with a 95% confidence half-width on each bar.
struct BarSeries {
  std::string name;
  std::vector<double> means;
  std::vector<double> errors;
};

void DrawGroupedBars(const char* title, const std::vector<std::string>& groups,
                     const std::vector<BarSeries>& series, const char* y_label);

void DrawHistogram(const char* title, const std::vector<double>& samples,
                   const char* x_label);

// Draws mean profit against review period with error bars and marks the best.
void DrawReviewPeriodPlot(const char* title,
                          const std::vector<store::SweepPoint>& points,
                          const store::SweepPoint& best);

// Draws a heatmap of mean profit (in thousands) with `levels_a` down the rows
// and `levels_b` across the columns. `points` is row-major.
void DrawProfitHeatmap(const char* title,
                       const std::vector<store::SweepPoint>& points,
                       const std::vector<int>& levels_a,
                       const std::vector<int>& levels_b);

void DrawMeasureTable(const char* id,
                      const std::vector<study::Measure>& measures);

void DrawTheoryTable(const char* id, const std::vector<study::TheoryRow>& rows);

void DrawComparisonTable(const char* id,
                         const std::vector<study::Comparison>& rows,
                         const char* before_label, const char* after_label);

// Draws a progress bar and the label of the running job.
void DrawProgress(double fraction, const char* label);

}  // namespace gui

#endif  // MODSIM_GUI_WIDGETS_H_
