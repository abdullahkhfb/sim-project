// Runs one long computation on a worker thread while the UI keeps drawing.

#ifndef MODSIM_GUI_BACKGROUND_JOB_H_
#define MODSIM_GUI_BACKGROUND_JOB_H_

#include <atomic>
#include <functional>
#include <optional>
#include <thread>
#include <utility>

#include "study/measures.h"

namespace gui {

// All member functions except the task itself are called from the UI thread.
template <typename Result>
class BackgroundJob {
 public:
  using Task = std::function<Result(const study::ProgressCallback&)>;

  BackgroundJob() = default;
  BackgroundJob(const BackgroundJob&) = delete;
  BackgroundJob& operator=(const BackgroundJob&) = delete;
  ~BackgroundJob() { Wait(); }

  // Starts `task` unless a job is already active. Returns whether it started.
  bool Start(Task task) {
    if (active_) {
      return false;
    }
    active_ = true;
    finished_ = false;
    progress_ = 0.0;
    result_.reset();
    thread_ = std::thread([this, task = std::move(task)]() {
      result_ = task([this](double fraction) { progress_ = fraction; });
      finished_ = true;
    });
    return true;
  }

  // True from Start until TakeResult returns the result.
  bool active() const { return active_; }

  double progress() const { return progress_; }

  // Blocks until the active job, if any, has finished.
  void Wait() {
    if (thread_.joinable()) {
      thread_.join();
    }
  }

  // Returns the result of a finished job once, and nothing otherwise.
  std::optional<Result> TakeResult() {
    if (!active_ || !finished_) {
      return std::nullopt;
    }
    Wait();
    active_ = false;
    std::optional<Result> result = std::move(result_);
    result_.reset();
    return result;
  }

 private:
  std::thread thread_;
  std::atomic<bool> finished_{false};
  std::atomic<double> progress_{0.0};
  std::optional<Result> result_;
  bool active_ = false;
};

}  // namespace gui

#endif  // MODSIM_GUI_BACKGROUND_JOB_H_
