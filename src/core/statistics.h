// src/core/statistics.h

#ifndef MODSIM_CORE_STATISTICS_H_
#define MODSIM_CORE_STATISTICS_H_

#include <cstddef>

namespace core
{

    /// @brief accumulates mean and variance using Welford's algorithm.

    class WelfordSum
    {
    public:
        void Add(double x);
        std::size_t count() const { return count_; }
        double mean() const { return mean_; }
        double variance() const;
        double ConfidenceInterval95() const;

    private:
        std::size_t count_ = 0;
        double mean_ = 0.0;
        double m2_ = 0.0;
    };

} // namespace core

#endif // MODSIM_CORE_STATISTICS_H_