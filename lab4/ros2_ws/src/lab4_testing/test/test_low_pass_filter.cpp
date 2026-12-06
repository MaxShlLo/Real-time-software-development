#include "lab4_testing/low_pass_filter.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <limits>
#include <stdexcept>

using lab4_testing::LowPassFilter;

TEST(LowPassFilterTest, PreservesConstantSignal)
{
  const auto result = LowPassFilter(0.25).apply({0.05, 0.05, 0.05, 0.05});
  ASSERT_EQ(result.size(), 4U);
  for (double y : result) {EXPECT_NEAR(y, 0.05, 1e-12);}
}

TEST(LowPassFilterTest, ComputesKnownStepResponse)
{
  const auto result = LowPassFilter(0.25).apply({0.0, 4.0, 4.0, 4.0});
  const std::vector<double> expected{0.0, 1.0, 1.75, 2.3125};
  ASSERT_EQ(result.size(), expected.size());
  for (std::size_t i = 0; i < result.size(); ++i) {EXPECT_NEAR(result[i], expected[i], 1e-12);}
}

TEST(LowPassFilterTest, AlphaOnePassesInputThrough)
{
  const std::vector<double> input{-2.0, 0.0, 3.0};
  EXPECT_EQ(LowPassFilter(1.0).apply(input), input);
}

TEST(LowPassFilterTest, AttenuatesResidualOscillation)
{
  std::vector<double> input;
  for (int i = 0; i < 100; ++i) {input.push_back(i % 2 == 0 ? 0.06 : 0.04);}
  const auto output = LowPassFilter(0.25).apply(input);
  const auto bounds = std::minmax_element(output.begin() + 50, output.end());
  EXPECT_LT((*bounds.second - *bounds.first) / 2.0, 0.003);
  EXPECT_NEAR(output.back(), 0.05, 0.002);
}

TEST(LowPassFilterTest, TreatsArraysAsIndependentRecords)
{
  const LowPassFilter filter;
  (void)filter.apply({0.0, 4.0, 4.0});
  EXPECT_EQ(filter.apply({8.0, 8.0}), (std::vector<double>{8.0, 8.0}));
}

TEST(LowPassFilterTest, RejectsInvalidAlphaWithException)
{
  for (double alpha : {0.0, -0.1, 1.1, std::numeric_limits<double>::quiet_NaN(),
      std::numeric_limits<double>::infinity()})
  {
    EXPECT_THROW((void)LowPassFilter(alpha), std::invalid_argument);
  }
}
