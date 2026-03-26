#include <cmath>
#include <cstdio>
#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/laser_scan.hpp"

#define RAD2DEG(x) ((x) * 180.0 / M_PI)

class YDLidarClientNode : public rclcpp::Node {
 public:
  YDLidarClientNode() : Node("ydlidar_client") {
    subscription_ = create_subscription<sensor_msgs::msg::LaserScan>(
        "/scan", rclcpp::SensorDataQoS(),
        [this](const sensor_msgs::msg::LaserScan::SharedPtr scan) {
          const auto count = static_cast<int>(scan->ranges.size());
          std::printf("[YDLIDAR INFO]: I heard a laser scan %s[%d]:\n",
                      scan->header.frame_id.c_str(), count);
          std::printf("[YDLIDAR INFO]: angle_range : [%f, %f]\n",
                      RAD2DEG(scan->angle_min), RAD2DEG(scan->angle_max));

          for (int i = 0; i < count; ++i) {
            const float degree = RAD2DEG(scan->angle_min + scan->angle_increment * i);
            if (degree > -5.0f && degree < 5.0f) {
              std::printf("[YDLIDAR INFO]: angle-distance : [%f, %f, %i]\n",
                          degree, scan->ranges[static_cast<std::size_t>(i)], i);
            }
          }
        });
  }

 private:
  rclcpp::Subscription<sensor_msgs::msg::LaserScan>::SharedPtr subscription_;
};

int main(int argc, char **argv) {
  rclcpp::init(argc, argv);
  auto node = std::make_shared<YDLidarClientNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
