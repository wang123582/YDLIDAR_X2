#include "ydlidar_helpers.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <sstream>

namespace ydlidar_ros2 {
namespace {

std::string trim(const std::string &value) {
  const auto begin = std::find_if_not(value.begin(), value.end(), [](unsigned char ch) {
    return std::isspace(ch) != 0;
  });
  const auto end = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char ch) {
    return std::isspace(ch) != 0;
  }).base();

  if (begin >= end) {
    return {};
  }

  return std::string(begin, end);
}

}  // namespace

std::vector<float> parseIgnoreArray(const std::string &input) {
  std::vector<float> values;
  std::stringstream stream(input);
  std::string token;

  while (std::getline(stream, token, ',')) {
    token = trim(token);
    if (token.empty()) {
      continue;
    }
    values.push_back(std::strtof(token.c_str(), nullptr));
  }

  return values;
}

bool isIgnoreArrayValid(const std::vector<float> &ignore_array) {
  if ((ignore_array.size() % 2U) != 0U) {
    return false;
  }

  for (float value : ignore_array) {
    if (value < -180.0f || value > 180.0f) {
      return false;
    }
  }

  return true;
}

double normalizeFrequency(double frequency) {
  if (frequency < 5.0) {
    return 7.0;
  }
  if (frequency > 12.0) {
    return 12.0;
  }
  return frequency;
}

void normalizeAngleLimits(double &angle_min, double &angle_max) {
  if (angle_max < angle_min) {
    std::swap(angle_min, angle_max);
  }
}

sensor_msgs::msg::LaserScan toLaserScanMessage(const LaserScan &scan,
                                               const std::string &frame_id) {
  sensor_msgs::msg::LaserScan message;
  message.header.stamp.sec = static_cast<int32_t>(scan.system_time_stamp / 1000000000ULL);
  message.header.stamp.nanosec = static_cast<uint32_t>(scan.system_time_stamp % 1000000000ULL);
  message.header.frame_id = frame_id;
  message.angle_min = scan.config.min_angle;
  message.angle_max = scan.config.max_angle;
  message.angle_increment = scan.config.ang_increment;
  message.scan_time = scan.config.scan_time;
  message.time_increment = scan.config.time_increment;
  message.range_min = scan.config.min_range;
  message.range_max = scan.config.max_range;
  message.ranges = scan.ranges;
  message.intensities = scan.intensities;
  return message;
}

}  // namespace ydlidar_ros2
