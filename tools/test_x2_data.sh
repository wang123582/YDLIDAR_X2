#!/bin/bash
pkill -f ydlidar 2>/dev/null || true
sudo rm -f /var/lock/LCK..* 2>/dev/null || true
sleep 1

source /opt/ros/humble/setup.bash
source ~/ydlidar_ros2_ws/install/setup.bash

# Start node in background
ros2 run ydlidar_ros2_driver ydlidar_ros2_driver_node \
  --ros-args --params-file ~/ydlidar_ros2_ws/src/ydlidar_ros2_driver/params/X2.yaml \
  > /tmp/ydlidar_x2.log 2>&1 &
NODE_PID=$!
sleep 6

echo "=== NODE LOG (key lines) ==="
grep -E 'info|error|warn|Version|Firmware|Model|Serial|Frequency|Sample|Size|scan' /tmp/ydlidar_x2.log | head -25

echo "=== SCAN HZ ==="
timeout 8 ros2 topic hz /scan 2>&1 | tail -3

echo "=== SCAN DATA ANALYSIS ==="
python3 << 'PYEOF'
import rclpy
from rclpy.node import Node
from rclpy.qos import QoSProfile, ReliabilityPolicy, HistoryPolicy
from sensor_msgs.msg import LaserScan
import math, time

rclpy.init()
node = Node('scan_checker')
qos = QoSProfile(
    reliability=ReliabilityPolicy.BEST_EFFORT,
    history=HistoryPolicy.KEEP_LAST,
    depth=5
)
data = []

def cb(msg):
    valid = [r for r in msg.ranges if r > 0.01 and r < msg.range_max and not math.isinf(r) and not math.isnan(r)]
    data.append({
        'total': len(msg.ranges),
        'valid': len(valid),
        'min_r': min(valid) if valid else 0,
        'max_r': max(valid) if valid else 0,
        'avg_r': sum(valid)/len(valid) if valid else 0,
        'angle_min_deg': math.degrees(msg.angle_min),
        'angle_max_deg': math.degrees(msg.angle_max),
        'angle_inc_deg': math.degrees(msg.angle_increment),
        'range_min': msg.range_min,
        'range_max': msg.range_max,
        'frame': msg.header.frame_id,
        'int_cnt': len(msg.intensities),
        'scan_time': msg.scan_time,
        'time_inc': msg.time_increment,
    })

sub = node.create_subscription(LaserScan, '/scan', cb, qos)
t0 = time.time()
while time.time() - t0 < 6 and len(data) < 40:
    rclpy.spin_once(node, timeout_sec=0.2)
node.destroy_node()
rclpy.shutdown()

if not data:
    print("NO DATA RECEIVED!")
    exit(1)

d = data[-1]
print(f"Collected {len(data)} scans")
print(f"--- LaserScan Message Fields ---")
print(f"  header.frame_id  : {d['frame']}")
print(f"  angle_min        : {d['angle_min_deg']:.2f} deg")
print(f"  angle_max        : {d['angle_max_deg']:.2f} deg")
print(f"  angle_increment  : {d['angle_inc_deg']:.4f} deg")
print(f"  scan_time        : {d['scan_time']:.6f} s")
print(f"  time_increment   : {d['time_inc']:.8f} s")
print(f"  range_min        : {d['range_min']:.2f} m")
print(f"  range_max        : {d['range_max']:.2f} m")
print(f"  ranges count     : {d['total']}")
print(f"  intensities count: {d['int_cnt']}")
print(f"--- Measurement Quality ---")
print(f"  valid points     : {d['valid']}/{d['total']} ({100*d['valid']/max(d['total'],1):.1f}%)")
print(f"  measured min dist: {d['min_r']:.3f} m")
print(f"  measured max dist: {d['max_r']:.3f} m")
print(f"  measured avg dist: {d['avg_r']:.3f} m")
vc = [x['valid'] for x in data]
print(f"--- Consistency ({len(data)} frames) ---")
print(f"  valid pts range  : [{min(vc)}, {max(vc)}]")
print(f"  valid pts avg    : {sum(vc)/len(vc):.1f}")
tc = [x['total'] for x in data]
print(f"  total pts range  : [{min(tc)}, {max(tc)}]")
PYEOF

# Check launch file exists
echo "=== LAUNCH FILES ==="
ls ~/ydlidar_ros2_ws/src/ydlidar_ros2_driver/launch/

# Test RViz launch
echo "=== RVIZ LAUNCH CHECK ==="
cat ~/ydlidar_ros2_ws/src/ydlidar_ros2_driver/launch/ydlidar_launch_view.py 2>/dev/null | head -40

kill $NODE_PID 2>/dev/null || true
wait $NODE_PID 2>/dev/null || true
echo "=== ALL TESTS DONE ==="
