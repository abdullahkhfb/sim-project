// Tests of the core library. Expected values are computed by hand from the
// definitions, not taken from the implementation.

#include <gtest/gtest.h>

#include <cmath>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "core/discrete_distribution.h"
#include "core/event_queue.h"
#include "core/metrics.h"
#include "core/random.h"
#include "core/statistics.h"
#include "core/theory_check.h"

namespace core {
namespace {

using Values = std::vector<double>;

TEST(RandomTest, SameSeedGivesSameStream) {
  Random a(42);
  Random b(42);
  for (int i = 0; i < 100; ++i) {
    EXPECT_EQ(a.Uniform01(), b.Uniform01());
  }
}

TEST(RandomTest, DifferentSeedsGiveDifferentStreams) {
  Random a(1);
  Random b(2);
  EXPECT_NE(a.Uniform01(), b.Uniform01());
}

TEST(RandomTest, Uniform01StaysInHalfOpenUnitInterval) {
  Random rng(7);
  double sum = 0.0;
  const int n = 200000;
  for (int i = 0; i < n; ++i) {
    const double u = rng.Uniform01();
    ASSERT_GE(u, 0.0);
    ASSERT_LT(u, 1.0);
    sum += u;
  }
  // Standard error is 0.2887 / sqrt(n) = 0.00065.
  EXPECT_NEAR(sum / n, 0.5, 0.003);
}

TEST(RandomTest, UniformRespectsBounds) {
  Random rng(7);
  for (int i = 0; i < 10000; ++i) {
    const double x = rng.Uniform(0.1, 1.0);
    ASSERT_GE(x, 0.1);
    ASSERT_LT(x, 1.0);
  }
}

TEST(RandomTest, BernoulliFrequencyMatchesProbability) {
  Random rng(11);
  const int n = 100000;
  int hits = 0;
  for (int i = 0; i < n; ++i) {
    hits += rng.Bernoulli(0.2) ? 1 : 0;
  }
  // Standard error is sqrt(0.2 * 0.8 / n) = 0.00126.
  EXPECT_NEAR(static_cast<double>(hits) / n, 0.2, 0.006);
}

TEST(RandomTest, BernoulliExtremes) {
  Random rng(3);
  for (int i = 0; i < 1000; ++i) {
    EXPECT_FALSE(rng.Bernoulli(0.0));
    EXPECT_TRUE(rng.Bernoulli(1.0));
  }
}

TEST(DiscreteDistributionTest, TheoreticalMomentsOfElderlyExamTable) {
  // Project description, Table 3: 7/0.2, 10/0.5, 15/0.3.
  const DiscreteDistribution d({7.0, 10.0, 15.0}, {0.2, 0.5, 0.3});
  EXPECT_NEAR(d.theoretical_mean(), 10.9, 1e-12);
  // 0.2 * 3.9^2 + 0.5 * 0.9^2 + 0.3 * 4.1^2 = 8.49.
  EXPECT_NEAR(d.theoretical_variance(), 8.49, 1e-12);
}

TEST(DiscreteDistributionTest, SampleFrequenciesMatchTable) {
  const Values values = {5.0, 10.0, 15.0, 20.0, 25.0};
  const Values probabilities = {0.05, 0.10, 0.25, 0.30, 0.30};
  const DiscreteDistribution d(values, probabilities);
  Random rng(99);
  const int n = 400000;
  std::vector<int> counts(values.size(), 0);
  for (int i = 0; i < n; ++i) {
    const double x = d.Sample(rng);
    bool found = false;
    for (std::size_t j = 0; j < values.size(); ++j) {
      if (x == values[j]) {
        ++counts[j];
        found = true;
      }
    }
    ASSERT_TRUE(found) << "sampled a value outside the table: " << x;
  }
  for (std::size_t j = 0; j < values.size(); ++j) {
    const double p = probabilities[j];
    const double tolerance = 5.0 * std::sqrt(p * (1.0 - p) / n);
    EXPECT_NEAR(static_cast<double>(counts[j]) / n, p, tolerance)
        << "value " << values[j];
  }
}

TEST(DiscreteDistributionTest, ZeroProbabilityOutcomeIsNeverSampled) {
  const DiscreteDistribution d({1.0, 2.0, 3.0}, {0.5, 0.5, 0.0});
  Random rng(5);
  for (int i = 0; i < 100000; ++i) {
    ASSERT_NE(d.Sample(rng), 3.0);
  }
}

TEST(DiscreteDistributionTest, SingleOutcomeIsAlwaysSampled) {
  const DiscreteDistribution d({4.0}, {1.0});
  Random rng(5);
  for (int i = 0; i < 1000; ++i) {
    ASSERT_EQ(d.Sample(rng), 4.0);
  }
}

TEST(DiscreteDistributionTest, ValidationRules) {
  EXPECT_TRUE(DiscreteDistribution::IsValid({1.0, 2.0}, {0.5, 0.5}));
  EXPECT_TRUE(DiscreteDistribution::IsValid({1.0, 2.0}, {0.5, 0.5 + 1e-7}));
  EXPECT_FALSE(DiscreteDistribution::IsValid({}, {}));
  EXPECT_FALSE(DiscreteDistribution::IsValid({1.0, 2.0}, {1.0}));
  EXPECT_FALSE(DiscreteDistribution::IsValid({1.0, 2.0}, {0.6, 0.6}));
  EXPECT_FALSE(DiscreteDistribution::IsValid({1.0, 2.0}, {0.3, 0.3}));
  EXPECT_FALSE(DiscreteDistribution::IsValid({1.0, 2.0}, {-0.5, 1.5}));
}

TEST(DiscreteDistributionDeathTest, InvalidTableTerminates) {
  EXPECT_DEATH(DiscreteDistribution({1.0, 2.0}, {0.6, 0.6}), "invalid");
}

TEST(RandomOutcomesTest, DistinctSortedIntegersInRange) {
  Random rng(17);
  std::set<double> seen;
  for (int i = 0; i < 2000; ++i) {
    const Values v = RandomOutcomes(4, 1, 15, rng);
    ASSERT_EQ(v.size(), 4u);
    for (std::size_t j = 0; j < v.size(); ++j) {
      ASSERT_GE(v[j], 1.0);
      ASSERT_LE(v[j], 15.0);
      ASSERT_EQ(v[j], std::floor(v[j]));
      if (j > 0) {
        ASSERT_GT(v[j], v[j - 1]);
      }
      seen.insert(v[j]);
    }
  }
  EXPECT_EQ(seen.size(), 15u);  // Every value in the range is reachable.
}

TEST(RandomOutcomesTest, FullRangeReturnsEveryValue) {
  Random rng(1);
  EXPECT_EQ(RandomOutcomes(3, 4, 6, rng), (Values{4, 5, 6}));
}

TEST(RandomOutcomesDeathTest, TooManyOutcomesTerminates) {
  Random rng(1);
  EXPECT_DEATH(RandomOutcomes(4, 1, 3, rng), "distinct");
}

TEST(RandomProbabilitiesTest, SumToOneAndStrictlyPositive) {
  Random rng(123);
  for (int size : {1, 3, 4, 5}) {
    const Values p = RandomProbabilities(size, rng);
    ASSERT_EQ(p.size(), static_cast<std::size_t>(size));
    double sum = 0.0;
    for (double x : p) {
      EXPECT_GT(x, 0.0);
      sum += x;
    }
    EXPECT_NEAR(sum, 1.0, 1e-12);
  }
}

TEST(RandomProbabilitiesTest, DeterministicPerSeedAndVariesAcrossSeeds) {
  Random a(1);
  Random b(1);
  Random c(2);
  EXPECT_EQ(RandomProbabilities(4, a), RandomProbabilities(4, b));
  Random d(1);
  EXPECT_NE(RandomProbabilities(4, d), RandomProbabilities(4, c));
}

TEST(EventQueueTest, OrdersByTime) {
  EventQueue queue;
  std::vector<int> order;
  queue.Schedule({3.0, 0, 0, [&order]() { order.push_back(3); }});
  queue.Schedule({1.0, 0, 0, [&order]() { order.push_back(1); }});
  queue.Schedule({2.0, 0, 0, [&order]() { order.push_back(2); }});
  EXPECT_EQ(queue.PeekNextTime(), 1.0);
  while (!queue.IsEmpty()) {
    queue.PopNext().callback();
  }
  EXPECT_EQ(order, (std::vector<int>{1, 2, 3}));
}

TEST(EventQueueTest, TiesBreakByPriorityThenInsertionOrder) {
  EventQueue queue;
  std::vector<int> order;
  queue.Schedule({5.0, 2, 0, [&order]() { order.push_back(20); }});
  queue.Schedule({5.0, 1, 0, [&order]() { order.push_back(10); }});
  queue.Schedule({5.0, 1, 0, [&order]() { order.push_back(11); }});
  queue.Schedule({5.0, 0, 0, [&order]() { order.push_back(0); }});
  while (!queue.IsEmpty()) {
    queue.PopNext().callback();
  }
  EXPECT_EQ(order, (std::vector<int>{0, 10, 11, 20}));
}

TEST(EventQueueDeathTest, PoppingAnEmptyQueueTerminates) {
  EventQueue queue;
  EXPECT_DEATH(queue.PopNext(), "empty");
  EXPECT_DEATH(queue.PeekNextTime(), "empty");
}

TEST(TimeAverageTest, PiecewiseConstantLevel) {
  // Idle on [0, 2), busy on [2, 5), idle on [5, 10): (2 + 0 + 5) / 10.
  TimeAverage idle(1.0);
  idle.SetLevel(0.0, 2.0);
  idle.SetLevel(1.0, 5.0);
  EXPECT_NEAR(idle.GetAverage(10.0), 0.7, 1e-12);
}

TEST(TimeAverageTest, InitialLevelAppliesUntilFirstChange) {
  TimeAverage idle(1.0);
  EXPECT_NEAR(idle.GetAverage(10.0), 1.0, 1e-12);
  idle.SetLevel(0.0, 4.0);
  EXPECT_NEAR(idle.GetAverage(10.0), 0.4, 1e-12);
}

TEST(TimeAverageTest, NonPositiveTotalTimeGivesZero) {
  TimeAverage idle(1.0);
  EXPECT_EQ(idle.GetAverage(0.0), 0.0);
}

TEST(WelfordSumTest, MeanVarianceAndMax) {
  WelfordSum w;
  for (double x : {2.0, 4.0, 4.0, 4.0, 5.0, 5.0, 7.0, 9.0}) {
    w.Add(x);
  }
  EXPECT_EQ(w.count(), 8u);
  EXPECT_NEAR(w.mean(), 5.0, 1e-12);
  // Sum of squared deviations is 32, so the sample variance is 32 / 7.
  EXPECT_NEAR(w.variance(), 32.0 / 7.0, 1e-12);
  EXPECT_EQ(w.max(), 9.0);
}

TEST(WelfordSumTest, MergeEqualsAddingEverySample) {
  WelfordSum all;
  WelfordSum first;
  WelfordSum second;
  for (double x : {2.0, 4.0, 4.0, 4.0}) {
    all.Add(x);
    first.Add(x);
  }
  for (double x : {5.0, 5.0, 7.0, 9.0}) {
    all.Add(x);
    second.Add(x);
  }
  first.Merge(second);
  EXPECT_EQ(first.count(), all.count());
  EXPECT_NEAR(first.mean(), all.mean(), 1e-12);
  EXPECT_NEAR(first.variance(), all.variance(), 1e-12);
  EXPECT_EQ(first.max(), 9.0);

  WelfordSum empty;
  empty.Merge(all);
  EXPECT_EQ(empty.count(), all.count());
  EXPECT_NEAR(empty.variance(), all.variance(), 1e-12);
  all.Merge(WelfordSum());
  EXPECT_EQ(all.count(), 8u);
}

TEST(WelfordSumTest, MaxOfNegativeSamples) {
  WelfordSum w;
  w.Add(-3.0);
  w.Add(-1.0);
  EXPECT_EQ(w.max(), -1.0);
}

TEST(WelfordSumTest, FewerThanTwoSamplesHaveNoSpread) {
  WelfordSum w;
  EXPECT_EQ(w.variance(), 0.0);
  EXPECT_EQ(w.ConfidenceInterval95(), 0.0);
  w.Add(3.0);
  EXPECT_EQ(w.variance(), 0.0);
  EXPECT_EQ(w.ConfidenceInterval95(), 0.0);
}

TEST(WelfordSumTest, ConfidenceIntervalUsesStudentT) {
  // Two samples: mean 2, variance 2, standard error 1, t(0.975, 1) = 12.706.
  WelfordSum two;
  two.Add(1.0);
  two.Add(3.0);
  EXPECT_NEAR(two.ConfidenceInterval95(), 12.706, 1e-9);

  // 1..30: variance 30 * 31 / 12 = 77.5, t(0.975, 29) = 2.045.
  WelfordSum thirty;
  for (int i = 1; i <= 30; ++i) {
    thirty.Add(i);
  }
  EXPECT_NEAR(thirty.ConfidenceInterval95(), 2.045 * std::sqrt(77.5 / 30.0),
              1e-9);
}

TEST(WelfordSumTest, LargeSampleUsesNormalCriticalValue) {
  WelfordSum w;
  for (int i = 0; i < 1000; ++i) {
    w.Add(i % 2);
  }
  EXPECT_NEAR(w.ConfidenceInterval95(), 1.96 * std::sqrt(w.variance() / 1000),
              1e-12);
}

TEST(WelfordSumTest, StableForLargeOffsets) {
  WelfordSum w;
  for (double x : {1e9 + 1.0, 1e9 + 2.0, 1e9 + 3.0}) {
    w.Add(x);
  }
  EXPECT_NEAR(w.mean(), 1e9 + 2.0, 1e-6);
  EXPECT_NEAR(w.variance(), 1.0, 1e-6);
}

TEST(TheoryCheckTest, MatchesWhenTheoryInsideConfidenceInterval) {
  WelfordSum w;
  for (double x : {9.0, 10.0, 11.0, 10.0}) {
    w.Add(x);
  }
  EXPECT_TRUE(MatchesTheory(10.2, w));
  EXPECT_FALSE(MatchesTheory(20.0, w));
}

TEST(TheoryCheckTest, PrintsVerdict) {
  WelfordSum w;
  for (double x : {9.0, 10.0, 11.0, 10.0}) {
    w.Add(x);
  }
  std::ostringstream out;
  PrintTheoryCheck(out, "example", 10.0, w);
  EXPECT_NE(out.str().find("example"), std::string::npos);
  EXPECT_NE(out.str().find("match"), std::string::npos);
  std::ostringstream bad;
  PrintTheoryCheck(bad, "example", 99.0, w);
  EXPECT_NE(bad.str().find("NO MATCH"), std::string::npos);
}

}  // namespace
}  // namespace core
