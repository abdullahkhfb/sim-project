// src/core/random.h
//
// seeded random number generation for every model in the project.

#ifndef MODSIM_CORE_RANDOM_H_
#define MODSIM_CORE_RANDOM_H_

#include <cstdint>
#include <random>

namespace core
{

    /// @brief a seeded pseudo-random number generator

    /// wraps std::mt19937_64 to guarantee reproducible runs. each model owns
    /// one instance. two models constructed with the same seed produce
    /// identical results.

    class Random
    {

    public:
        /// @brief constructs a generator with a deterministic seed.
        /// @param seed the seed. use distinct seeds per replication.

        explicit Random(std::uint64_t seed);

        /// @brief returns the next uniform double in [0, 1).

        double Uniform01();

        /// @brief returns the next uniform double in [low, high).
        /// @param low inclusive lower bound.
        /// @param high exclusive upper bound.

        double Uniform(double low, double high);

        /// @brief draws a bernoulli trial with success probability p.
        /// @param p success probability. must be in [0, 1].
        /// @return true with probability p, false otherwise.

        bool Bernoulli(double p);

    private:
        std::mt19937_64 engine_; ///< underlying engine.
    };

} // namespace core

#endif // MODSIM_CORE_RANDOM_H_
