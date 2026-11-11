#include "core/theory_check.h"
#include <iomanip>
#include <iostream>

namespace core
{

    void PrintTheoryCheck(const std::string &name, double theoretical,
                          const WelfordSum &experimental)
    {
        std::cout << std::left << std::setw(20) << name
                  << " | Theoretical: " << std::fixed << std::setprecision(2) << theoretical
                  << " | Experimental: " << experimental.mean()
                  << " ± " << experimental.ConfidenceInterval95() << "\n";
    }

} // namespace core