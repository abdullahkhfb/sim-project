// src/core/metrics.h

#ifndef MODSIM_CORE_METRICS_H_
#define MODSIM_CORE_METRICS_H_

namespace core
{

    /// @brief accumulates the area under a step-function over time.
    class TimeAverage
    {
    public:
        void AddLevel(double new_level, double current_time);
        double GetAverage(double total_time) const;

    private:
        double last_time_ = 0.0;
        double current_level_ = 0.0;
        double area_ = 0.0;
    };

} // namespace core

#endif // MODSIM_CORE_METRICS_H_