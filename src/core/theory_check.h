#ifndef MODSIM_CORE_THEORY_CHECK_H_
#define MODSIM_CORE_THEORY_CHECK_H_

#include <string>
#include "core/statistics.h"

namespace core
{

    /// @brief prints a comparison between a theoretical and experimental mean.

    void PrintTheoryCheck(const std::string &name, double theoretical, const WelfordSum &experimental);

} // namespace core
#endif