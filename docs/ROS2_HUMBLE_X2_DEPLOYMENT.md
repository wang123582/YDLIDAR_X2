# YDLIDAR X2 — ROS2 Humble 部署指南（Sunrise aarch64）

> 在 Sunrise 开发板（Ubuntu 22.04 aarch64）上部署官方 `ydlidar_ros2_driver`，驱动 YDLIDAR X2 雷达。
> 因 ROS2 Humble 与驱动源码存在兼容性问题，需手动修补后才能编译运行。

---

## 目录

1. [硬件环境](#硬件环境)
2. [安装 YDLidar-SDK](#安装-ydlidar-sdk)
3. [克隆 ROS2 驱动](#克隆-ros2-驱动)
4. [Humble 兼容性修补](#humble-兼容性修补)
5. [USB 串口配置](#usb-串口配置)
6. [X2 参数配置](#x2-参数配置)
7. [编译](#编译)
8. [运行与验证](#运行与验证)
9. [RViz 可视化](#rviz-可视化)
10. [扫描数据指标](#扫描数据指标)
11. [故障排查](#故障排查)

---

## 硬件环境

| 项目 | 值 |
|------|------|
| 开发板 | Sunrise（aarch64） |
| 系统 | Ubuntu 22.04.5 LTS |
| 内核 | 6.1.112-rt43 PREEMPT_RT |
| ROS2 | Humble（`/opt/ros/humble`） |
| 雷达 | YDLIDAR X2（Model F2, Firmware 3.5, HW v2） |
| 串口芯片 | CH340（USB VID:PID = `1a86:7523`） |
| 串口设备 | `/dev/ttyUSB0` → `/dev/serial/by-id/usb-1a86_USB2.0-Serial-if00-port0` |
| 波特率 | 115200 |
| 通信协议 | 单通道三角测距（`isSingleChannel: true`, `lidar_type: 1`） |

---

## 安装 YDLidar-SDK

官方 SDK 仓库：<https://github.com/YDLIDAR/YDLidar-SDK>

```bash
# 若开发板无法直连 GitHub，可通过 HTTP 代理
export http_proxy=http://192.168.31.30:10001
export https_proxy=http://192.168.31.30:10001

cd ~
git clone --depth 1 https://github.com/YDLIDAR/YDLidar-SDK.git
cd YDLidar-SDK
mkdir build && cd build
cmake ..
make -j$(nproc)
sudo make install
```

安装后 SDK 位于 `/usr/local/lib/libydlidar_sdk.a` 和 `/usr/local/include/`。

验证版本：
```bash
ls /usr/local/lib/libydlidar_sdk*
# 本次安装版本：SDK 1.2.19
```

---

## 克隆 ROS2 驱动

官方驱动仓库：<https://github.com/YDLIDAR/ydlidar_ros2_driver>

```bash
mkdir -p ~/ydlidar_ros2_ws/src && cd ~/ydlidar_ros2_ws/src
git clone --depth 1 https://github.com/YDLIDAR/ydlidar_ros2_driver.git
```

---

## Humble 兼容性修补

### 问题 1：`declare_parameter()` 无默认值

ROS2 Humble 删除了 `declare_parameter("name")` 无默认值的重载，编译报错：

```
error: no matching function for call to
  'rclcpp::Node::declare_parameter(const char [5])'
```

**修复**：为每个 `declare_parameter` 添加模板类型和默认值。

修改文件：`src/ydlidar_ros2_driver_node.cpp`

```diff
-  node->declare_parameter("port");
+  node->declare_parameter<std::string>("port", "/dev/ydlidar");

-  node->declare_parameter("baudrate");
+  node->declare_parameter<int>("baudrate", 230400);

-  node->declare_parameter("fixed_resolution");
+  node->declare_parameter<bool>("fixed_resolution", false);
```

完整列表（25+ 处参数）：

| 参数名 | 类型 | 默认值 |
|--------|------|--------|
| `port` | `std::string` | `"/dev/ydlidar"` |
| `ignore_array` | `std::string` | `""` |
| `frame_id` | `std::string` | `"laser_frame"` |
| `baudrate` | `int` | `230400` |
| `lidar_type` | `int` | `TYPE_TRIANGLE` |
| `device_type` | `int` | `YDLIDAR_TYPE_SERIAL` |
| `sample_rate` | `int` | `9` |
| `abnormal_check_count` | `int` | `4` |
| `intensity_bit` | `int` | `0` |
| `fixed_resolution` | `bool` | `false` |
| `reversion` | `bool` | `true` |
| `inverted` | `bool` | `true` |
| `auto_reconnect` | `bool` | `true` |
| `isSingleChannel` | `bool` | `false` |
| `intensity` | `bool` | `false` |
| `support_motor_dtr` | `bool` | `false` |
| `debug` | `bool` | `false` |
| `invalid_range_is_inf` | `bool` | `false` |
| `angle_max` | `double` | `180.0` |
| `angle_min` | `double` | `-180.0` |
| `range_max` | `double` | `64.0` |
| `range_min` | `double` | `0.1` |
| `frequency` | `double` | `10.0` |
| `m1_mode` | `int` | `0` |
| `m2_mode` | `int` | `0` |
| `m3_mode` | `int` | `1` |

### 问题 2：YAML `float` → C++ `double` 类型不匹配

ROS2 YAML 参数加载器将 `12.0` 这类浮点数解析为 `double`，但源码中使用 `float` 类型的变量接收并传给 `declare_parameter<float>`，导致运行时类型错误：

```
rclcpp::ParameterTypeException: parameter 'range_max' has invalid type:
  expected [double] got [double]
```

**修复**：将 `angle_max`, `angle_min`, `range_max`, `range_min`, `frequency` 这 5 个浮点参数改为 `double` 声明，同时用 `static_cast<float>` 转换后传给 SDK（SDK 接口需要 `float*`）。

```diff
-  float f_optvalue = 180.0f;
-  node->declare_parameter("angle_max");
+  double f_optvalue = 180.0;
+  node->declare_parameter<double>("angle_max", 180.0);
   node->get_parameter("angle_max", f_optvalue);
-  laser.setlidaropt(LidarPropMaxAngle, &f_optvalue, sizeof(float));
+  float f_tmp = static_cast<float>(f_optvalue);
+  laser.setlidaropt(LidarPropMaxAngle, &f_tmp, sizeof(float));
```

对 `angle_min`, `range_max`, `range_min`, `frequency` 同理。

---

## USB 串口配置

### udev 规则

创建 `/etc/udev/rules.d/ydlidar-ch340.rules`：

```
KERNEL=="ttyUSB*", ATTRS{idVendor}=="1a86", ATTRS{idProduct}=="7523", MODE:="0666", GROUP:="dialout", SYMLINK+="ydlidar"
```

```bash
sudo udevadm control --reload-rules
sudo udevadm trigger
```

### 推荐：使用 by-id 路径

避免 `ttyUSB0/1` 编号漂移，在 YAML 中使用稳定路径：

```
port: /dev/serial/by-id/usb-1a86_USB2.0-Serial-if00-port0
```

### 权限

确保用户属于 `dialout` 组：

```bash
sudo usermod -aG dialout $USER
# 重新登录生效
```

---

## X2 参数配置

文件：`params/X2.yaml`

```yaml
ydlidar_ros2_driver_node:
  ros__parameters:
    port: /dev/serial/by-id/usb-1a86_USB2.0-Serial-if00-port0
    frame_id: laser_frame
    ignore_array: ""
    baudrate: 115200
    lidar_type: 1           # TYPE_TRIANGLE
    device_type: 0          # YDLIDAR_TYPE_SERIAL
    sample_rate: 3          # 3K samples/sec
    abnormal_check_count: 4
    fixed_resolution: true
    reversion: false
    inverted: false
    auto_reconnect: true
    isSingleChannel: true   # X2 为单通道
    intensity_bit: 0
    intensity: false         # X2 不支持强度
    support_motor_dtr: true  # X2 通过 DTR 控制电机
    angle_max: 180.0
    angle_min: -180.0
    range_max: 12.0          # X2 最远 12m
    range_min: 0.1           # X2 最近 0.1m
    frequency: 10.0          # 10Hz 扫描频率
    invalid_range_is_inf: false
```

---

## 编译

```bash
source /opt/ros/humble/setup.bash
cd ~/ydlidar_ros2_ws
colcon build --symlink-install
source install/setup.bash
```

首次编译时间约 1-2 分钟（aarch64）。

---

## 运行与验证

### 启动节点

```bash
source /opt/ros/humble/setup.bash
source ~/ydlidar_ros2_ws/install/setup.bash

ros2 run ydlidar_ros2_driver ydlidar_ros2_driver_node \
  --ros-args --params-file ~/ydlidar_ros2_ws/src/ydlidar_ros2_driver/params/X2.yaml
```

### 启动成功日志关键行

```
[info] SDK Version: 1.2.19
[info] Lidar successfully connected [/dev/serial/by-id/...:115200]
[info] Lidar running correctly! The health status good
[info] Module device info
Firmware version: 3.5
Model: F2
Serial: 2022022200020145
[info] Scan Frequency: 10.00Hz
[info] Fixed Size: 720
[info] Sample Rate: 3.00K
```

### 验证话题频率

```bash
ros2 topic hz /scan
# 输出示例：
# average rate: 6.060
# min: 0.164s max: 0.167s std dev: 0.00067s
```

> **注意**：X2 物理扫描频率为 10Hz，但 ROS2 话题发布频率约 6Hz。
> 这是因为 SDK 的 `fixed_resolution: true` 会对齐点数到 720/490，合并部分帧数据。

### 使用 launch 文件

```bash
ros2 launch ydlidar_ros2_driver ydlidar_launch.py \
  params_file:=$HOME/ydlidar_ros2_ws/src/ydlidar_ros2_driver/params/X2.yaml
```

---

## RViz 可视化

```bash
export DISPLAY=:0  # 若通过 SSH，需设置 X11 显示

ros2 launch ydlidar_ros2_driver ydlidar_launch_view.py \
  params_file:=$HOME/ydlidar_ros2_ws/src/ydlidar_ros2_driver/params/X2.yaml
```

或手动启动 RViz：

```bash
# 终端 1：启动雷达节点
ros2 run ydlidar_ros2_driver ydlidar_ros2_driver_node \
  --ros-args --params-file ~/ydlidar_ros2_ws/src/ydlidar_ros2_driver/params/X2.yaml

# 终端 2：启动 RViz
rviz2 -d ~/ydlidar_ros2_ws/src/ydlidar_ros2_driver/config/ydlidar.rviz
```

RViz 配置要点：
- **Fixed Frame**：`laser_frame`
- **LaserScan Topic**：`/scan`
- **Reliability Policy**：`Best Effort`（驱动使用 `SensorDataQoS`）

![RViz Screenshot](rviz_screenshot.png)

---

## 扫描数据指标

以下数据来自实际测试（室内环境，2026-03-23）：

| 指标 | 值 |
|------|------|
| 话题 | `/scan` (`sensor_msgs/msg/LaserScan`) |
| 坐标系 | `laser_frame` |
| 发布频率 | ~6.06 Hz |
| 角度范围 | -180° ~ +180°（全 360°） |
| 角度分辨率 | 0.7362° |
| 每帧点数 | 490（固定） |
| 有效点比例 | ~39% (189/490) |
| 测量最近距离 | 0.123 m |
| 测量最远距离 | 7.543 m |
| 测量平均距离 | 1.309 m |
| scan_time | 0.162 s |
| time_increment | 0.000329 s |
| range_min | 0.10 m |
| range_max | 12.00 m |
| 强度数据 | 490 个（但 X2 不支持真实强度，值为 0） |
| 帧间一致性 | 有效点数 [179, 202]，总点数恒定 490 |

> 39% 有效点比例在室内密闭环境中属正常范围——无障碍方向的激光超出量程返回 0 或 inf。

### QoS 注意事项

驱动使用 `SensorDataQoS`（**BEST_EFFORT** reliability），订阅 `/scan` 时需匹配：

```python
from rclpy.qos import QoSProfile, ReliabilityPolicy, HistoryPolicy

qos = QoSProfile(
    reliability=ReliabilityPolicy.BEST_EFFORT,
    history=HistoryPolicy.KEEP_LAST,
    depth=5
)
sub = node.create_subscription(LaserScan, '/scan', callback, qos)
```

```cpp
auto qos = rclcpp::SensorDataQoS();
auto sub = node->create_subscription<sensor_msgs::msg::LaserScan>("/scan", qos, callback);
```

若使用默认 QoS（RELIABLE），会收到警告且**无法接收任何数据**：

```
[WARN] New publisher discovered on topic '/scan', offering incompatible QoS.
No messages will be received from it. Last incompatible policy: RELIABILITY
```

---

## 故障排查

### 1. 编译报错 `no matching function for call to 'declare_parameter'`

**原因**：ROS2 Humble 移除了无默认值的 `declare_parameter()` 重载。
**修复**：见 [Humble 兼容性修补](#humble-兼容性修补)。

### 2. 运行时报 `ParameterTypeException: expected [double] got [double]`

**原因**：YAML 加载浮点数为 `double`，但代码中声明为 `float`/`int`。
**修复**：将浮点参数类型从 `float` 改为 `double`，SDK 调用处加 `static_cast<float>`。

### 3. `health code: ffffffff`

**原因**：SDK 版本过旧（1.3.9 等），不支持该型号雷达。
**修复**：升级到 YDLidar-SDK v1.2.19+。

### 4. 串口打开失败 / Permission denied

```bash
sudo chmod 666 /dev/ttyUSB0
# 或永久方案：添加 udev 规则 + 加入 dialout 组
```

### 5. 串口被锁

```bash
sudo rm -f /var/lock/LCK..*
```

### 6. `ros2 topic list` 报 xmlrpc RuntimeError

该板卡的 ROS2 Humble 安装在非交互式 SSH 下调用部分 CLI 工具可能触发 `xmlrpc.client.Fault`。
`ros2 topic hz` 正常工作，`ros2 topic echo` 需在本地终端使用。

### 7. 订阅 `/scan` 无数据

**原因**：QoS 不匹配（RELIABLE vs BEST_EFFORT）。
**修复**：订阅方使用 `BEST_EFFORT` reliability，见 [QoS 注意事项](#qos-注意事项)。

### 8. `Real point count > fixed point count` 警告

正常现象。实际扫描点数（~495）轻微大于固定分辨率（490），SDK 会截断多余点。不影响使用。

---

## 快速启动脚本

```bash
#!/bin/bash
# start_x2.sh - 一键启动 YDLIDAR X2
source /opt/ros/humble/setup.bash
source ~/ydlidar_ros2_ws/install/setup.bash
sudo rm -f /var/lock/LCK..* 2>/dev/null
ros2 run ydlidar_ros2_driver ydlidar_ros2_driver_node \
  --ros-args --params-file ~/ydlidar_ros2_ws/src/ydlidar_ros2_driver/params/X2.yaml
```

---

## 参考链接

- YDLidar-SDK：<https://github.com/YDLIDAR/YDLidar-SDK>
- ydlidar_ros2_driver：<https://github.com/YDLIDAR/ydlidar_ros2_driver>
- YDLIDAR X2 产品页：<https://www.ydlidar.com/products/view/6.html>
- ROS2 Humble 迁移：<https://docs.ros.org/en/humble/Releases/Release-Humble-Hawksbill.html>
