#include <gtest/gtest.h>

#include "ydlidar_helpers.hpp"

namespace {

using ydlidar_ros2::isIgnoreArrayValid;
using ydlidar_ros2::normalizeAngleLimits;
using ydlidar_ros2::normalizeFrequency;
using ydlidar_ros2::parseIgnoreArray;
using ydlidar_ros2::toLaserScanMessage;

TEST(ParseIgnoreArray, ReturnsEmptyForBlankInput) {
  EXPECT_TRUE(parseIgnoreArray("").empty());
  EXPECT_TRUE(parseIgnoreArray("   ").empty());
}

TEST(ParseIgnoreArray, ParsesCommaSeparatedFloats) {
  const auto values = parseIgnoreArray("1, 2.5,-3");

  ASSERT_EQ(values.size(), 3u);
  EXPECT_FLOAT_EQ(values[0], 1.0f);
  EXPECT_FLOAT_EQ(values[1], 2.5f);
  EXPECT_FLOAT_EQ(values[2], -3.0f);
}

TEST(ValidateIgnoreArray, RejectsOddLengthInput) {
  EXPECT_FALSE(isIgnoreArrayValid({1.0f, 2.0f, 3.0f}));
}

TEST(ValidateIgnoreArray, RejectsAnglesOutsideSupportedRange) {
  EXPECT_FALSE(isIgnoreArrayValid({-181.0f, 0.0f}));
  EXPECT_FALSE(isIgnoreArrayValid({0.0f, 181.0f}));
}

TEST(ValidateIgnoreArray, AcceptsEvenPairsWithinSupportedRange) {
  EXPECT_TRUE(isIgnoreArrayValid({-180.0f, -90.0f, 90.0f, 180.0f}));
}

TEST(NormalizeFrequency, PreservesLegacyBoundsBehavior) {
  EXPECT_DOUBLE_EQ(normalizeFrequency(4.0), 7.0);
  EXPECT_DOUBLE_EQ(normalizeFrequency(7.5), 7.5);
  EXPECT_DOUBLE_EQ(normalizeFrequency(13.0), 12.0);
}

TEST(NormalizeAngleLimits, SwapsOutOfOrderLimits) {
  double angle_min = 30.0;
  double angle_max = -30.0;

  normalizeAngleLimits(angle_min, angle_max);

  EXPECT_DOUBLE_EQ(angle_min, -30.0);
  EXPECT_DOUBLE_EQ(angle_max, 30.0);
}

TEST(ToLaserScanMessage, CopiesSdkScanFieldsIntoRosMessage) {
  LaserScan scan;
  scan.system_time_stamp = 1234567890ULL;
  scan.config.min_angle = -1.57f;
  scan.config.max_angle = 1.57f;
  scan.config.ang_increment = 0.01f;
  scan.config.scan_time = 0.1f;
  scan.config.time_increment = 0.001f;
  scan.config.min_range = 0.08f;
  scan.config.max_range = 16.0f;
  scan.ranges = {1.0f, 2.0f};
  scan.intensities = {3.0f, 4.0f};

  const auto message = toLaserScanMessage(scan, "laser_frame");

  EXPECT_EQ(message.header.frame_id, "laser_frame");
  EXPECT_EQ(message.header.stamp.sec, 1);
  EXPECT_EQ(message.header.stamp.nanosec, 234567890u);
  EXPECT_FLOAT_EQ(message.angle_min, -1.57f);
  EXPECT_FLOAT_EQ(message.angle_max, 1.57f);
  EXPECT_FLOAT_EQ(message.angle_increment, 0.01f);
  EXPECT_FLOAT_EQ(message.scan_time, 0.1f);
  EXPECT_FLOAT_EQ(message.time_increment, 0.001f);
  EXPECT_FLOAT_EQ(message.range_min, 0.08f);
  EXPECT_FLOAT_EQ(message.range_max, 16.0f);
  ASSERT_EQ(message.ranges.size(), 2u);
  ASSERT_EQ(message.intensities.size(), 2u);
  EXPECT_FLOAT_EQ(message.ranges[0], 1.0f);
  EXPECT_FLOAT_EQ(message.ranges[1], 2.0f);
  EXPECT_FLOAT_EQ(message.intensities[0], 3.0f);
  EXPECT_FLOAT_EQ(message.intensities[1], 4.0f);
}

}  // namespace
