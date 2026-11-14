// The Problem 1 (medical clinic) page: parameters, run control and results.

#ifndef MODSIM_GUI_CLINIC_VIEW_H_
#define MODSIM_GUI_CLINIC_VIEW_H_

#include <array>
#include <cstdint>
#include <optional>
#include <string>

#include "clinic/clinic_config.h"
#include "core/discrete_distribution.h"
#include "gui/background_job.h"
#include "gui/widgets.h"
#include "study/clinic_study.h"

namespace gui {

class ClinicView {
 public:
  ClinicView();

  // Draws the page inside the current window.
  void Draw();

  // Replaces every table and parameter by those generated for `source`.
  void Generate(core::ProbabilitySource source, uint64_t table_seed);

  // Starts a study with the current inputs. Returns false if the tables are
  // invalid or a study is already running.
  bool StartRun();

  bool running() const { return job_.active(); }

  void set_replications(int replications) { replications_ = replications; }
  void set_run_length(double minutes) { run_length_ = minutes; }

  // Blocks until the running study, if any, has finished.
  void Wait();

  const std::optional<study::ClinicStudy>& study() const { return study_; }

 private:
  void DrawSettings();
  void DrawResults();
  void DrawCharts(const study::ClinicStudy& study);
  void Collect();
  bool TablesValid() const;
  clinic::ClinicConfig BuildConfig() const;

  clinic::ClinicConfig base_;
  TableEditor interarrival_;
  TableEditor nurse_middle_age_;
  TableEditor nurse_elderly_;
  TableEditor exam_middle_age_;
  TableEditor exam_elderly_;
  double middle_age_probability_ = 0.7;
  double balk_probability_ = 0.2;
  double balk_wait_threshold_ = 20.0;

  int source_index_ = 0;
  int table_seed_ = 2026;
  int base_seed_ = 100;
  int replications_ = 500;
  double run_length_ = 480.0;
  bool edited_ = false;

  BackgroundJob<study::ClinicStudy> job_;
  std::optional<study::ClinicStudy> study_;
  std::array<char, 260> export_path_{};
  std::string status_;
};

}  // namespace gui

#endif  // MODSIM_GUI_CLINIC_VIEW_H_
