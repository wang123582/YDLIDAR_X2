#pragma once

#include <string>
#include <vector>

#include "ydlidar_protocol.h"
#include "sensor_msgs/msg/laser_scan.hpp"

namespace ydlidar_ros2 {

std::vector<float> parseIgnoreArray(const std::string &input);

bool isIgnoreArrayValid(const std::vector<float> &ignore_array);

double normalizeFrequency(double frequency);

void normalizeAngleLimits(double &angle_min, double &angle_max);

sensor_msgs::msg::LaserScan toLaserScanMessage(const LaserScan &scan,
                                               const std::string &frame_id);

}  // namespace ydlidar_ros2
