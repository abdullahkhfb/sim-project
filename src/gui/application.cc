#include "gui/application.h"

#include "imgui.h"

namespace gui {

void Application::Draw() {
  const ImGuiViewport* viewport = ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(viewport->WorkPos);
  ImGui::SetNextWindowSize(viewport->WorkSize);
  constexpr ImGuiWindowFlags kFlags =
      ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
      ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;
  if (ImGui::Begin("Modelling and Simulation", nullptr, kFlags)) {
    int problem = static_cast<int>(problem_);
    ImGui::RadioButton("Problem 1: Medical Clinic", &problem,
                       static_cast<int>(Problem::kClinic));
    ImGui::SameLine();
    ImGui::RadioButton("Problem 2: Electric Appliance Store", &problem,
                       static_cast<int>(Problem::kStore));
    problem_ = static_cast<Problem>(problem);
    ImGui::Separator();
    if (problem_ == Problem::kClinic) {
      clinic_.Draw();
    } else {
      store_.Draw();
    }
  }
  ImGui::End();
}

}  // namespace gui
