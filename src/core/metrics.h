// Time-weighted statistics.

#ifndef MODSIM_CORE_METRICS_H_
#define MODSIM_CORE_METRICS_H_

namespace core {

// Time average of a piecewise-constant level, e.g. a 0/1 server-idle flag.
// Times passed to SetLevel must not decrease.
class TimeAverage {
 public:
  explicit TimeAverage(double initial_level = 0.0)
      : current_level_(initial_level) {}

  // Records that the level changes to `new_level` at `current_time`.
  void SetLevel(double new_level, double current_time);

  // Returns the average level over [0, total_time].
  double GetAverage(double total_time) const;

 private:
  double last_time_ = 0.0;
  double current_level_;
  double area_ = 0.0;
};

}  // namespace core

#endif  // MODSIM_CORE_METRICS_H_
