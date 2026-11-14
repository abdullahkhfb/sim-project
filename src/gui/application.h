// The top-level window: a problem selector over the two study pages.

#ifndef MODSIM_GUI_APPLICATION_H_
#define MODSIM_GUI_APPLICATION_H_

#include "gui/clinic_view.h"
#include "gui/store_view.h"

namespace gui {

enum class Problem { kClinic, kStore };

class Application {
 public:
  // Draws one frame of widgets. Call between ImGui::NewFrame and
  // ImGui::Render, with ImGui and ImPlot contexts current.
  void Draw();

  void SelectProblem(Problem problem) { problem_ = problem; }
  Problem problem() const { return problem_; }

  ClinicView& clinic() { return clinic_; }
  StoreView& store() { return store_; }

 private:
  Problem problem_ = Problem::kClinic;
  ClinicView clinic_;
  StoreView store_;
};

}  // namespace gui

#endif  // MODSIM_GUI_APPLICATION_H_
