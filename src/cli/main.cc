// src/cli/main.cc

#include <iomanip>
#include <iostream>
#include <vector>

#include "store/store_config.h"
#include "store/store_experiment.h"

/// @brief Entry point for the headless CLI runner.
int main()
{
  std::cout << "=== Store Parameter Sweep ===\n\n";

  // 1. Create the configuration using PDF tables (randomize = false).
  store::StoreConfig config = store::MakeDefaultConfig(42, false);

  // 2. Create the experiment runner with base seed 100.
  store::StoreExperiment experiment(config, 100);

  // 3. Define the parameters to test.
  std::vector<int> n_vals = {2, 4, 6};  // Review periods
  std::vector<int> a_vals = {120, 160}; // Order qty A
  std::vector<int> b_vals = {20, 40};   // Order qty B

  // 4. Run sweep: 30 replications of 365 days each.
  auto results = experiment.RunSweep(n_vals, a_vals, b_vals, 30, 365);

  // 5. Print results.
  std::cout << std::fixed << std::setprecision(2);
  std::cout << "  N |  mA |  mB | Mean Profit +/- 95% CI\n";
  std::cout << "----|-----|-----|-----------------------\n";

  for (const auto &pt : results)
  {
    std::cout << std::setw(3) << pt.n << " | "
              << std::setw(3) << pt.mA << " | "
              << std::setw(3) << pt.mB << " | "
              << pt.mean_profit << " +/- " << pt.ci95_profit << "\n";
  }

  return 0;
}