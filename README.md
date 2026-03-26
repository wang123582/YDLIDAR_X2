# YDLIDAR_X2 修改版仓库

这个仓库不是官方原样镜像，而是基于 `EAIBOT/ydlidar` 的**修改版工作仓库**，包含：

- ROS/ROS2 适配相关代码调整
- `YDLIDAR X2` 在 `ROS2 Humble` 上的部署与测试文档
- RViz 验证截图
- 用于开发板排障/验证的辅助脚本

## 你应该先看这里

- 部署文档：[`docs/ROS2_HUMBLE_X2_DEPLOYMENT.md`](docs/ROS2_HUMBLE_X2_DEPLOYMENT.md)
- RViz 截图：[`docs/rviz_screenshot.png`](docs/rviz_screenshot.png)
- 测试脚本：[`tools/`](tools)

## 当前仓库内容说明

### 代码改动

主要修改位于：

- `src/ydlidar_node.cpp`
- `src/ydlidar_client.cpp`
- `src/ydlidar_helpers.cpp`
- `src/ydlidar_helpers.hpp`
- `launch/lidar.launch.py`
- `config/ydlidar.yaml`
- `test/ydlidar_helpers_test.cpp`

### 文档与验证资料

- `docs/ROS2_HUMBLE_X2_DEPLOYMENT.md`：开发板部署、SDK 安装、ROS2 编译、参数、故障修复记录
- `docs/rviz_screenshot.png`：开发板 RViz 实测截图
- `tools/`：用于数据测试、RViz 启动、截图的辅助脚本

## 实测环境

- 开发板：Sunrise
- 系统：Ubuntu 22.04.5 LTS aarch64
- ROS2：Humble
- 雷达型号：YDLIDAR X2
- USB 串口芯片：CH340

## 说明

仓库保留了上游项目基础结构，但当前 GitHub 首页以**本项目修改内容和部署文档**为主。

如果你要看上游原始说明，请参考上游仓库：

- <https://github.com/EAIBOT/ydlidar>
