// Tests of the electric appliance store model. Expected values come from the
// project description (tables and rules) or from hand-simulated scenarios, not
// from the implementation under test.

#include <gtest/gtest.h>

#include <cmath>
#include <vector>

#include "core/discrete_distribution.h"
#include "store/store_config.h"
#include "store/store_experiment.h"
#include "store/store_simulation.h"

namespace store {
namespace {

using core::DiscreteDistribution;
using core::ProbabilitySource;
using Values = std::vector<double>;

DiscreteDistribution Constant(double value) {
  return DiscreteDistribution({value}, {1.0});
}

// A deterministic store: every day 10 units of A and 3 units of B are
// demanded and every order takes `lead_time` days.
StoreConfig FixedConfig(double lead_time, const StorePolicy& policy) {
  StoreConfig config = MakeStoreConfig(ProbabilitySource::kSpecification, 0);
  config.demand_a = Constant(10.0);
  config.demand_b = Constant(3.0);
  config.lead_time = Constant(lead_time);
  config.policy = policy;
  return config;
}

TEST(StoreConfigTest, SpecificationMatchesProjectTables) {
  const StoreConfig config =
      MakeStoreConfig(ProbabilitySource::kSpecification, 123);

  // Table 1: daily demand for product A.
  EXPECT_EQ(config.demand_a.values(), (Values{5, 10, 15, 20, 25}));
  EXPECT_EQ(config.demand_a.probabilities(),
            (Values{0.05, 0.10, 0.25, 0.30, 0.30}));
  // Table 2: daily demand for product B.
  EXPECT_EQ(config.demand_b.values(), (Values{3, 4, 5}));
  EXPECT_EQ(config.demand_b.probabilities(), (Values{0.50, 0.35, 0.15}));
  // Table 3: lead time in days.
  EXPECT_EQ(config.lead_time.values(), (Values{1, 2, 3}));
  EXPECT_EQ(config.lead_time.probabilities(), (Values{0.40, 0.35, 0.25}));
}

TEST(StoreConfigTest, SpecificationParametersMatchProjectText) {
  const StoreConfig config =
      MakeStoreConfig(ProbabilitySource::kSpecification, 0);
  EXPECT_EQ(config.capacity_cubic_feet, 300);
  EXPECT_EQ(config.footprint_a, 1);
  EXPECT_EQ(config.footprint_b, 4);
  EXPECT_EQ(config.profit_a, 20.0);
  EXPECT_EQ(config.profit_b, 80.0);
  EXPECT_EQ(config.initial_inventory_a, 100);
  EXPECT_EQ(config.initial_inventory_b, 20);
  EXPECT_EQ(config.policy.review_period_n, 4);
  EXPECT_EQ(config.policy.order_up_to_a, 160);
  EXPECT_EQ(config.policy.order_up_to_b, 40);
}

TEST(StoreConfigTest, SpecificationTheoreticalMeans) {
  const StoreConfig config =
      MakeStoreConfig(ProbabilitySource::kSpecification, 0);
  // 5*0.05 + 10*0.1 + 15*0.25 + 20*0.3 + 25*0.3.
  EXPECT_NEAR(config.demand_a.theoretical_mean(), 18.5, 1e-12);
  // 3*0.5 + 4*0.35 + 5*0.15.
  EXPECT_NEAR(config.demand_b.theoretical_mean(), 3.65, 1e-12);
  // 1*0.4 + 2*0.35 + 3*0.25.
  EXPECT_NEAR(config.lead_time.theoretical_mean(), 1.85, 1e-12);
}

// Checks that `d` has `size` strictly increasing integer outcomes inside
// [low, high] and probabilities that are positive and sum to 1.
void ExpectRandomTable(const DiscreteDistribution& d, std::size_t size,
                       double low, double high) {
  ASSERT_EQ(d.values().size(), size);
  double sum = 0.0;
  for (std::size_t i = 0; i < size; ++i) {
    EXPECT_EQ(d.values()[i], std::floor(d.values()[i]));
    EXPECT_GE(d.values()[i], low);
    EXPECT_LE(d.values()[i], high);
    if (i > 0) {
      EXPECT_GT(d.values()[i], d.values()[i - 1]);
    }
    EXPECT_GT(d.probabilities()[i], 0.0);
    sum += d.probabilities()[i];
  }
  EXPECT_NEAR(sum, 1.0, 1e-12);
}

TEST(StoreConfigTest, RandomRandomisesOutcomesAndProbabilities) {
  const StoreConfig spec =
      MakeStoreConfig(ProbabilitySource::kSpecification, 0);
  bool outcomes_differ = false;
  for (uint64_t seed : {1, 2, 3, 4, 5}) {
    const StoreConfig random =
        MakeStoreConfig(ProbabilitySource::kRandom, seed);
    ExpectRandomTable(random.demand_a, 5, 1, 40);
    ExpectRandomTable(random.demand_b, 3, 1, 10);
    ExpectRandomTable(random.lead_time, 3, 1, 5);
    EXPECT_NE(random.demand_a.probabilities(), spec.demand_a.probabilities());
    outcomes_differ =
        outcomes_differ || random.demand_a.values() != spec.demand_a.values();
  }
  EXPECT_TRUE(outcomes_differ);
}

TEST(StoreConfigTest, RandomProbabilitiesDependOnlyOnSeed) {
  const StoreConfig a = MakeStoreConfig(ProbabilitySource::kRandom, 5);
  const StoreConfig b = MakeStoreConfig(ProbabilitySource::kRandom, 5);
  const StoreConfig c = MakeStoreConfig(ProbabilitySource::kRandom, 6);
  EXPECT_EQ(a.demand_a.probabilities(), b.demand_a.probabilities());
  EXPECT_EQ(a.lead_time.probabilities(), b.lead_time.probabilities());
  EXPECT_EQ(a.demand_a.values(), b.demand_a.values());
  EXPECT_NE(a.demand_a.probabilities(), c.demand_a.probabilities());
}

TEST(StoreSimulationTest, SalesAndProfitWithoutReviews) {
  // The review period is longer than the run, so nothing is ever ordered.
  StoreSimulation sim(FixedConfig(2, {100, 160, 40}), 1);
  sim.Start();
  sim.Run(5);
  const StoreStats& s = sim.stats();

  EXPECT_EQ(sim.inventory_a(), 50);
  EXPECT_EQ(sim.inventory_b(), 5);
  EXPECT_EQ(s.days_simulated, 5);
  // 5 days x (10 x 20 + 3 x 80).
  EXPECT_EQ(s.total_profit, 2200.0);
  EXPECT_NEAR(s.AverageEndingInventoryA(), (90 + 80 + 70 + 60 + 50) / 5.0,
              1e-12);
  EXPECT_NEAR(s.AverageEndingInventoryB(), (17 + 14 + 11 + 8 + 5) / 5.0, 1e-12);
  EXPECT_EQ(s.units_ordered_a, 0);
  EXPECT_TRUE(sim.pending_orders().empty());
}

TEST(StoreSimulationTest, UnmetDemandIsLostNotBackordered) {
  StoreSimulation sim(FixedConfig(2, {100, 160, 40}), 1);
  sim.Start();
  sim.Run(8);
  const StoreStats& s = sim.stats();

  // B: 20 units, 3 a day. Days 1-6 sell 3 each, day 7 sells the last 2 (loses
  // 1) and day 8 loses all 3.
  EXPECT_EQ(sim.inventory_b(), 0);
  EXPECT_EQ(s.units_sold_b, 20);
  EXPECT_EQ(s.lost_sales_b, 4);
  EXPECT_EQ(s.lost_sales_a, 0);
  EXPECT_EQ(s.total_profit, 8 * 10 * 20.0 + 20 * 80.0);
}

TEST(StoreSimulationTest, OrderBringsInventoryUpToTargetAndArrivesNextDay) {
  // Review every 2 days, one-day lead time, targets A = 100 and B = 20.
  StoreSimulation sim(FixedConfig(1, {2, 100, 20}), 1);
  sim.Start();
  sim.Run(6);
  const StoreStats& s = sim.stats();

  // Closing inventory alternates 90/17 and 80/14; every review orders back up
  // to 100/20 (20 and 6 units) and the order is on the shelf the next morning.
  EXPECT_NEAR(s.AverageEndingInventoryA(), 85.0, 1e-12);
  EXPECT_NEAR(s.AverageEndingInventoryB(), 15.5, 1e-12);
  EXPECT_EQ(s.total_profit, 6 * 440.0);
  EXPECT_EQ(s.units_ordered_a, 60);
  EXPECT_EQ(s.units_ordered_b, 18);
  EXPECT_EQ(s.units_received_a, 40);
  EXPECT_EQ(s.units_received_b, 12);
  ASSERT_EQ(sim.pending_orders().size(), 1u);
  EXPECT_EQ(sim.pending_orders()[0].arrival_day, 7);
}

TEST(StoreSimulationTest, OrderPlacedAtCloseOfDayArrivesLeadTimeDaysLater) {
  // Placed at the close of day 2 with a 2-day lead time, the order is on the
  // shelf at the beginning of day 4 and not before.
  StoreSimulation sim(FixedConfig(2, {2, 100, 20}), 1);
  sim.Start();
  sim.Run(4);
  const StoreStats& s = sim.stats();

  // Closing A: 90, 80, 70, then 70 + 20 - 10 = 80.
  EXPECT_NEAR(s.AverageEndingInventoryA(), (90 + 80 + 70 + 80) / 4.0, 1e-12);
  EXPECT_NEAR(s.AverageEndingInventoryB(), (17 + 14 + 11 + 14) / 4.0, 1e-12);
}

TEST(StoreSimulationTest, OrdersAreLimitedByShelfSpaceWithProductAFirst) {
  // After day 1 the store holds 90 A and 17 B and wants 200 A and 40 B. It
  // has 300 - (90 + 68) = 142 ft3 free: all 110 A fit, leaving room for only
  // 8 B.
  StoreSimulation sim(FixedConfig(1, {1, 200, 40}), 1);
  sim.Start();
  sim.Run(1);
  EXPECT_EQ(sim.stats().units_ordered_a, 110);
  EXPECT_EQ(sim.stats().units_ordered_b, 8);
}

TEST(StoreSimulationTest, OutstandingOrdersCountTowardsTheInventoryPosition) {
  // Review every day with a 3-day lead time: after day 1 the store orders 10
  // A and 3 B, which are still in transit at the day 2 review, so that
  // review orders only what was sold since.
  StoreSimulation sim(FixedConfig(3, {1, 100, 20}), 1);
  sim.Start();
  sim.Run(2);
  EXPECT_EQ(sim.stats().units_ordered_a, 20);
  EXPECT_EQ(sim.stats().units_ordered_b, 6);
}

TEST(StoreSimulationTest, ShelfSpaceIsNeverExceeded) {
  const StoreConfig base =
      MakeStoreConfig(ProbabilitySource::kSpecification, 0);
  for (int n : {1, 2, 4, 7}) {
    StoreConfig config = base;
    config.policy = {n, 160, 40};
    StoreSimulation sim(config, 21);
    sim.Start();
    for (int day = 1; day <= 365; ++day) {
      sim.Run(day);
      int space = sim.inventory_a() * config.footprint_a +
                  sim.inventory_b() * config.footprint_b;
      for (const PendingOrder& order : sim.pending_orders()) {
        space += order.quantity_a * config.footprint_a +
                 order.quantity_b * config.footprint_b;
      }
      ASSERT_LE(space, config.capacity_cubic_feet)
          << "n=" << n << " day=" << day;
    }
  }
}

TEST(StoreSimulationTest, OrdersOvertakingEachOtherAreStillReceivedOnTime) {
  // With daily reviews a 1-day order can be placed after a 3-day order and
  // arrive before it.
  StoreConfig config = MakeStoreConfig(ProbabilitySource::kSpecification, 0);
  config.lead_time = DiscreteDistribution({1.0, 3.0}, {0.5, 0.5});
  config.policy = {1, 160, 40};
  StoreSimulation sim(config, 3);
  sim.Start();
  sim.Run(300);
  const StoreStats& s = sim.stats();

  for (const PendingOrder& order : sim.pending_orders()) {
    EXPECT_GT(order.arrival_day, 300);
  }
  EXPECT_EQ(s.lost_sales_a, 0);
  EXPECT_LE(sim.pending_orders().size(), 3u);
}

TEST(StoreSimulationTest, UnitsAreConservedAndProfitIsDerivedFromSales) {
  for (ProbabilitySource source :
       {ProbabilitySource::kSpecification, ProbabilitySource::kRandom}) {
    for (int n : {1, 2, 3, 4, 6, 10}) {
      StoreConfig config = MakeStoreConfig(source, 4);
      config.policy = {n, 160, 40};
      StoreSimulation sim(config, 8);
      sim.Start();
      sim.Run(365);
      const StoreStats& s = sim.stats();

      int pending_a = 0;
      int pending_b = 0;
      for (const PendingOrder& order : sim.pending_orders()) {
        pending_a += order.quantity_a;
        pending_b += order.quantity_b;
      }
      EXPECT_EQ(
          config.initial_inventory_a + s.units_received_a - s.units_sold_a,
          sim.inventory_a())
          << "n=" << n;
      EXPECT_EQ(
          config.initial_inventory_b + s.units_received_b - s.units_sold_b,
          sim.inventory_b())
          << "n=" << n;
      EXPECT_EQ(s.units_ordered_a - s.units_received_a, pending_a);
      EXPECT_EQ(s.units_ordered_b - s.units_received_b, pending_b);
      EXPECT_EQ(s.total_profit, s.units_sold_a * 20.0 + s.units_sold_b * 80.0);
      EXPECT_EQ(s.days_simulated, 365);
      EXPECT_EQ(s.demand_a.count(), 365u);
      EXPECT_EQ(s.units_sold_a + s.lost_sales_a,
                static_cast<int>(std::lround(s.demand_a.mean() * 365)));
    }
  }
}

// The sampled demands and lead times must reproduce the theoretical means of
// their tables.
void ExpectSamplesMatchTables(const StoreConfig& base, uint64_t seed) {
  StoreConfig config = base;
  config.policy = {1, 160, 40};
  StoreSimulation sim(config, seed);
  sim.Start();
  sim.Run(30000);
  const StoreStats& s = sim.stats();

  const auto expect_near_theory = [](const core::WelfordSum& observed,
                                     const DiscreteDistribution& table,
                                     const char* name) {
    ASSERT_GT(observed.count(), 300u) << name;
    const double tolerance =
        5.0 * std::sqrt(table.theoretical_variance() / observed.count());
    EXPECT_NEAR(observed.mean(), table.theoretical_mean(), tolerance) << name;
  };
  expect_near_theory(s.demand_a, config.demand_a, "demand_a");
  expect_near_theory(s.demand_b, config.demand_b, "demand_b");
  expect_near_theory(s.lead_time, config.lead_time, "lead_time");
}

TEST(StoreSimulationTest, SpecificationSamplesMatchTheoreticalMeans) {
  ExpectSamplesMatchTables(
      MakeStoreConfig(ProbabilitySource::kSpecification, 0), 11);
}

TEST(StoreSimulationTest, RandomSamplesMatchTheirOwnTheoreticalMeans) {
  for (uint64_t seed : {1, 2, 3}) {
    SCOPED_TRACE(seed);
    ExpectSamplesMatchTables(MakeStoreConfig(ProbabilitySource::kRandom, seed),
                             seed + 100);
  }
}

TEST(StoreSimulationTest, SameSeedGivesIdenticalRuns) {
  const StoreConfig config =
      MakeStoreConfig(ProbabilitySource::kSpecification, 0);
  StoreSimulation a(config, 9);
  StoreSimulation b(config, 9);
  a.Start();
  b.Start();
  a.Run(365);
  b.Run(365);
  EXPECT_EQ(a.stats().total_profit, b.stats().total_profit);
  EXPECT_EQ(a.inventory_a(), b.inventory_a());
}

TEST(StoreExperimentTest, ReplicationsAreReproducibleAndCounted) {
  const StoreConfig config =
      MakeStoreConfig(ProbabilitySource::kSpecification, 0);
  const StorePolicy policy{4, 160, 40};
  const StoreAggregate a = StoreExperiment(config, 5).Run(policy, 20, 365);
  const StoreAggregate b = StoreExperiment(config, 5).Run(policy, 20, 365);
  EXPECT_EQ(a.profit.count(), 20u);
  EXPECT_EQ(a.profit.mean(), b.profit.mean());
  EXPECT_GT(a.profit.variance(), 0.0);
}

TEST(StoreExperimentTest, PerRunProfitsMatchTheAggregate) {
  const StoreConfig config =
      MakeStoreConfig(ProbabilitySource::kSpecification, 0);
  const StoreAggregate a =
      StoreExperiment(config, 5).Run(StorePolicy{4, 160, 40}, 20, 365);
  ASSERT_EQ(a.run_profit.size(), 20u);
  double sum = 0.0;
  for (double profit : a.run_profit) {
    sum += profit;
  }
  EXPECT_NEAR(sum / 20.0, a.profit.mean(), 1e-6);
}

TEST(StoreExperimentTest, BaselinePolicyResultsAreWithinPhysicalBounds) {
  const StoreConfig config =
      MakeStoreConfig(ProbabilitySource::kSpecification, 0);
  const StoreAggregate a =
      StoreExperiment(config, 5).Run({4, 160, 40}, 100, 365);

  // Expected demand is worth 18.5 * 20 + 3.65 * 80 = 662 LE a day, which no
  // policy can beat on average; the baseline should come reasonably close.
  const double daily_profit = a.profit.mean() / 365.0;
  EXPECT_LT(daily_profit, 662.0 + 3.0);
  EXPECT_GT(daily_profit, 500.0);
  // The shelf space bounds the average closing inventory.
  EXPECT_GT(a.ending_inventory_a.mean(), 0.0);
  EXPECT_LT(a.ending_inventory_a.mean(), 300.0);
  EXPECT_GT(a.ending_inventory_b.mean(), 0.0);
  EXPECT_LT(a.ending_inventory_b.mean(), 75.0);
  EXPECT_NEAR(a.demand_a.mean(), 18.5, 0.15);
  EXPECT_NEAR(a.demand_b.mean(), 3.65, 0.05);
}

TEST(StoreExperimentTest, SweepCoversEveryCombinationInOrder) {
  const StoreConfig config =
      MakeStoreConfig(ProbabilitySource::kSpecification, 0);
  const StoreExperiment experiment(config, 5);
  const std::vector<SweepPoint> points =
      experiment.RunSweep({2, 4}, {120, 160}, {20, 40}, 10, 100);

  ASSERT_EQ(points.size(), 8u);
  EXPECT_EQ(points.front().policy.review_period_n, 2);
  EXPECT_EQ(points.front().policy.order_up_to_a, 120);
  EXPECT_EQ(points.front().policy.order_up_to_b, 20);
  EXPECT_EQ(points.back().policy.review_period_n, 4);
  EXPECT_EQ(points.back().policy.order_up_to_a, 160);
  EXPECT_EQ(points.back().policy.order_up_to_b, 40);
  for (const SweepPoint& point : points) {
    const StoreAggregate direct = experiment.Run(point.policy, 10, 100);
    EXPECT_EQ(point.mean_profit, direct.profit.mean());
    EXPECT_EQ(point.ci95_profit, direct.profit.ConfidenceInterval95());
  }
}

TEST(StoreExperimentTest, HigherTargetsSellMoreWhenSpaceAllows) {
  // Targets of 20 A and 5 B cannot cover a day's demand of 18.5 A and
  // 3.65 B once lead times are included; 160/40 can.
  const StoreConfig config =
      MakeStoreConfig(ProbabilitySource::kSpecification, 0);
  const StoreExperiment experiment(config, 5);
  const StoreAggregate low = experiment.Run({4, 20, 5}, 30, 365);
  const StoreAggregate high = experiment.Run({4, 160, 40}, 30, 365);
  EXPECT_GT(high.profit.mean(), low.profit.mean());
  EXPECT_GT(low.lost_sales_a.mean(), high.lost_sales_a.mean());
}

}  // namespace
}  // namespace store
