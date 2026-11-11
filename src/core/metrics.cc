// src/core/metrics.cc

#include "core/metrics.h"

namespace core
{

    void TimeAverage::AddLevel(double new_level, double current_time)
    {
        area_ += current_level_ * (current_time - last_time_);
        last_time_ = current_time;
        current_level_ = new_level;
    }

    double TimeAverage::GetAverage(double total_time) const
    {
        if (total_time <= 0.0)
            return 0.0;
        double final_area = area_ + (current_level_ * (total_time - last_time_));
        return final_area / total_time;
    }

} // namespace core