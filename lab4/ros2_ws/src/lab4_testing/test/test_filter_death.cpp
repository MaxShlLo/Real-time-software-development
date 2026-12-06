// Аварійні тести без ROS.
#include "lab4_testing/low_pass_filter.hpp"
#include <gtest/gtest.h>
#include <limits>

TEST(FilterDeathTest, EmptyArrayAborts)
{
  EXPECT_DEATH((void)lab4_testing::LowPassFilter().apply({}), "EMPTY_INPUT");
}

TEST(FilterDeathTest, NanArrayAborts)
{
  const double nan = std::numeric_limits<double>::quiet_NaN();
  EXPECT_DEATH((void)lab4_testing::LowPassFilter().apply({0.0, nan}), "NON_FINITE_INPUT");
}

TEST(FilterDeathTest, InfiniteArrayAborts)
{
  const double inf = std::numeric_limits<double>::infinity();
  EXPECT_DEATH((void)lab4_testing::LowPassFilter().apply({inf}), "NON_FINITE_INPUT");
}
