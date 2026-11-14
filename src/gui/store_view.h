// The Problem 2 (electric appliance store) page: parameters, run control and
// results.

#ifndef MODSIM_GUI_STORE_VIEW_H_
#define MODSIM_GUI_STORE_VIEW_H_

#include <array>
#include <cstdint>
#include <optional>
#include <string>

#include "core/discrete_distribution.h"
#include "gui/background_job.h"
#include "gui/widgets.h"
#include "store/store_config.h"
#include "study/store_study.h"

namespace gui {

class StoreView {
 public:
  StoreView();

  // Draws the page inside the current window.
  void Draw();

  // Replaces every table and parameter by those generated for `source`.
  void Generate(core::ProbabilitySource source, uint64_t table_seed);

  // Starts a study with the current inputs. Returns false if the tables are
  // invalid or a study is already running.
  bool StartRun();

  bool running() const { return job_.active(); }

  void set_replications(int replications) { replications_ = replications; }
  void set_sweep_replications(int replications) {
    sweep_replications_ = replications;
  }
  void set_run_days(int days) { run_days_ = days; }
  void set_max_review_period(int days) { max_review_period_ = days; }

  // Blocks until the running study, if any, has finished.
  void Wait();

  const std::optional<study::StoreStudy>& study() const { return study_; }

 private:
  void DrawSettings();
  void DrawResults();
  void DrawCharts(const study::StoreStudy& study);
  void Collect();
  bool TablesValid() const;
  store::StoreConfig BuildConfig() const;

  store::StoreConfig base_;
  TableEditor demand_a_;
  TableEditor demand_b_;
  TableEditor lead_time_;
  int review_period_ = 4;
  int order_up_to_a_ = 160;
  int order_up_to_b_ = 40;

  int source_index_ = 0;
  int table_seed_ = 2026;
  int base_seed_ = 100;
  int replications_ = 100;
  int sweep_replications_ = 50;
  int run_days_ = 365;
  int max_review_period_ = 10;
  bool edited_ = false;

  BackgroundJob<study::StoreStudy> job_;
  std::optional<study::StoreStudy> study_;
  std::array<char, 260> export_path_{};
  std::string status_;
};

}  // namespace gui

#endif  // MODSIM_GUI_STORE_VIEW_H_
