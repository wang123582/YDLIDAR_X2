#!/bin/bash
source /opt/ros/humble/setup.bash
source ~/ydlidar_ros2_ws/install/setup.bash
export DISPLAY=:0

pkill -f ydlidar 2>/dev/null
pkill -f rviz2 2>/dev/null
sudo rm -f /var/lock/LCK..* 2>/dev/null
sleep 1

# Start node
ros2 run ydlidar_ros2_driver ydlidar_ros2_driver_node \
  --ros-args --params-file ~/ydlidar_ros2_ws/src/ydlidar_ros2_driver/params/X2.yaml \
  > /tmp/ydlidar_node.log 2>&1 &
NODE_PID=$!
echo "Node PID=$NODE_PID"
sleep 5

# Start rviz2
rviz2 -d ~/ydlidar_ros2_ws/src/ydlidar_ros2_driver/config/ydlidar.rviz \
  > /tmp/rviz2.log 2>&1 &
RVIZ_PID=$!
echo "RViz PID=$RVIZ_PID"
sleep 8

echo "=== Node log ==="
tail -10 /tmp/ydlidar_node.log
echo "=== RViz log ==="
tail -20 /tmp/rviz2.log
echo "=== Processes ==="
ps aux | grep -E 'rviz|ydlidar' | grep -v grep

# Take screenshot
sleep 2
import -window root /tmp/rviz_screenshot.png 2>/dev/null && echo "Screenshot saved" || \
  scrot /tmp/rviz_screenshot.png 2>/dev/null && echo "Scrot screenshot saved" || \
  echo "No screenshot tool available"
