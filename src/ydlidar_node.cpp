#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/laser_scan.hpp"

#include "CYdLidar.h"
#include "ydlidar_helpers.hpp"

#include <cstdio>
#include <string>
#include <vector>

using namespace ydlidar;

#define ROS2_VERSION "0.1.0"

int main(int argc, char *argv[]) {
  std::printf("__   ______  _     ___ ____    _    ____  \n");
  std::printf("\\ \\ / /  _ \\| |   |_ _|  _ \\  / \\  |  _ \\ \n");
  std::printf(" \\ V /| | | | |    | || | | |/ _ \\ | |_) | \n");
  std::printf("  | | | |_| | |___ | || |_| / ___ \\|  _ <  \n");
  std::printf("  |_| |____/|_____|___|____/_/   \\_\\_| \\_\\ \n\n");
  std::fflush(stdout);

  rclcpp::init(argc, argv);
  auto node = rclcpp::Node::make_shared("ydlidar_node");

  RCLCPP_INFO(node->get_logger(), "[YDLIDAR INFO] Current ROS2 Driver Version: %s", ROS2_VERSION);

  node->declare_parameter<std::string>("port", "/dev/ydlidar");
  node->declare_parameter<int>("baudrate", 115200);
  node->declare_parameter<std::string>("frame_id", "laser_frame");
  node->declare_parameter<bool>("resolution_fixed", true);
  node->declare_parameter<bool>("intensity", false);
  node->declare_parameter<bool>("low_exposure", false);
  node->declare_parameter<bool>("auto_reconnect", true);
  node->declare_parameter<bool>("reversion", false);
  node->declare_parameter<double>("angle_max", 180.0);
  node->declare_parameter<double>("angle_min", -180.0);
  node->declare_parameter<int>("samp_rate", 4);
  node->declare_parameter<double>("range_max", 16.0);
  node->declare_parameter<double>("range_min", 0.08);
  node->declare_parameter<double>("frequency", 7.0);
  node->declare_parameter<std::string>("ignore_array", "");

  std::string port = node->get_parameter("port").as_string();
  int baudrate = node->get_parameter("baudrate").as_int();
  std::string frame_id = node->get_parameter("frame_id").as_string();
  bool resolution_fixed = node->get_parameter("resolution_fixed").as_bool();
  bool intensities = node->get_parameter("intensity").as_bool();
  bool low_exposure = node->get_parameter("low_exposure").as_bool();
  bool auto_reconnect = node->get_parameter("auto_reconnect").as_bool();
  bool reversion = node->get_parameter("reversion").as_bool();
  double angle_max = node->get_parameter("angle_max").as_double();
  double angle_min = node->get_parameter("angle_min").as_double();
  int samp_rate = node->get_parameter("samp_rate").as_int();
  double max_range = node->get_parameter("range_max").as_double();
  double min_range = node->get_parameter("range_min").as_double();
  double frequency = node->get_parameter("frequency").as_double();
  std::string ignore_array_text = node->get_parameter("ignore_array").as_string();

  auto ignore_array = ydlidar_ros2::parseIgnoreArray(ignore_array_text);
  if (!ydlidar_ros2::isIgnoreArrayValid(ignore_array)) {
    RCLCPP_ERROR(node->get_logger(), "ignore_array must contain angle pairs within [-180, 180]");
    rclcpp::shutdown();
    return 1;
  }

  frequency = ydlidar_ros2::normalizeFrequency(frequency);
  ydlidar_ros2::normalizeAngleLimits(angle_min, angle_max);

  CYdLidar laser;
  laser.setSerialPort(port);
  laser.setSerialBaudrate(baudrate);
  laser.setIntensities(intensities);
  laser.setMaxRange(static_cast<float>(max_range));
  laser.setMinRange(static_cast<float>(min_range));
  laser.setMaxAngle(static_cast<float>(angle_max));
  laser.setMinAngle(static_cast<float>(angle_min));
  laser.setReversion(reversion);
  laser.setFixedResolution(resolution_fixed);
  laser.setAutoReconnect(auto_reconnect);
  laser.setExposure(low_exposure);
  laser.setScanFrequency(static_cast<int>(frequency));
  laser.setSampleRate(samp_rate);
  laser.setIgnoreArray(ignore_array);

  if (!laser.initialize()) {
    RCLCPP_ERROR(node->get_logger(), "Failed to initialize lidar on port %s", port.c_str());
    rclcpp::shutdown();
    return 1;
  }

  auto scan_pub = node->create_publisher<sensor_msgs::msg::LaserScan>("scan", rclcpp::SensorDataQoS());
  rclcpp::WallRate loop_rate(30.0);

  while (rclcpp::ok()) {
    bool hardware_error = false;
    LaserScan scan;
    if (laser.doProcessSimple(scan, hardware_error)) {
      auto message = ydlidar_ros2::toLaserScanMessage(scan, frame_id);
      scan_pub->publish(message);
    } else if (hardware_error) {
      RCLCPP_ERROR(node->get_logger(), "Hardware error while reading scan data");
    }

    rclcpp::spin_some(node);
    loop_rate.sleep();
  }

  laser.turnOff();
  RCLCPP_INFO(node->get_logger(), "[YDLIDAR INFO] Now YDLIDAR is stopping .......");
  laser.disconnecting();
  rclcpp::shutdown();
  return 0;
}
