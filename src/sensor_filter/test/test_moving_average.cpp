#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>

#include "sensor_filter/moving_average.hpp"

using sensor_filter::MovingAverage;

// 値を加え、平均が expected になることを確かめる
static void expect_add(MovingAverage & avg, double value, double expected)
{
  const auto r = avg.add(value);
  ASSERT_TRUE(r.has_value()) << value << " を加えても平均が返ってこない";
  EXPECT_NEAR(*r, expected, 1e-9);
}

TEST(MovingAverage, AveragesWhatIsThereUntilFull)
{
  MovingAverage avg(3);
  EXPECT_EQ(avg.count(), 0u);
  expect_add(avg, 10.0, 10.0);
  expect_add(avg, 20.0, 15.0);
  EXPECT_EQ(avg.count(), 2u);
}

TEST(MovingAverage, DropsOldestWhenFull)
{
  MovingAverage avg(3);
  expect_add(avg, 10.0, 10.0);
  expect_add(avg, 20.0, 15.0);
  expect_add(avg, 30.0, 20.0);
  expect_add(avg, 40.0, 30.0);  // 10 が抜けて (20 + 30 + 40) / 3
  EXPECT_EQ(avg.count(), 3u);
}

TEST(MovingAverage, StartsOverAfterReset)
{
  MovingAverage avg(3);
  expect_add(avg, 10.0, 10.0);
  expect_add(avg, 20.0, 15.0);
  avg.reset();
  EXPECT_EQ(avg.count(), 0u);
  expect_add(avg, 50.0, 50.0);
}

TEST(MovingAverage, IgnoresNonNumbers)
{
  MovingAverage avg(3);
  expect_add(avg, 10.0, 10.0);
  EXPECT_FALSE(avg.add(std::nan("")).has_value());
  EXPECT_FALSE(avg.add(std::numeric_limits<double>::infinity()).has_value());
  EXPECT_EQ(avg.count(), 1u);
  expect_add(avg, 20.0, 15.0);
}

TEST(MovingAverage, WindowOfOneReturnsInput)
{
  MovingAverage avg(1);
  expect_add(avg, 10.0, 10.0);
  expect_add(avg, 20.0, 20.0);
}

TEST(MovingAverage, RejectsZeroWindow)
{
  EXPECT_THROW(MovingAverage(0), std::invalid_argument);
}
