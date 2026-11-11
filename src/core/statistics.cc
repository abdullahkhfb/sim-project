// src/core/statistics.cc

#include "core/statistics.h"

#include <cmath>

namespace core
{

    void WelfordSum::Add(double x)
    {
        ++count_;
        const double delta = x - mean_;
        mean_ += delta / static_cast<double>(count_);
        const double delta2 = x - mean_;
        m2_ += delta * delta2;
    }

    double WelfordSum::variance() const
    {
        if (count_ < 2)
            return 0.0;
        return m2_ / static_cast<double>(count_ - 1);
    }

    double WelfordSum::ConfidenceInterval95() const
    {
        if (count_ < 2)
            return 0.0;
        const double standard_error = std::sqrt(variance() / static_cast<double>(count_));
        return 1.96 * standard_error;
    }

} // namespace core