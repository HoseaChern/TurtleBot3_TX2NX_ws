# M2 上位机与传感器硬件外部接口实验记录

本文是 M2 阶段实测结果的唯一来源. 连接步骤, 驱动构建与实验命令见同目录 `reproduction.md`, 器件外部接口依据见 `../references.md` 的 [H1] 至 [H7].

当前状态: M2 构建日志, D435 数据流与可视化样本, RPLIDAR 数据流与可视化样本均已归档并通过. 日志归档目录为 PC 侧 `experiments/logs/M2/`.

## 1. M2 日志索引

| 类别 | 实验项 | 执行端 | 日志文件名 |
| --- | --- | --- | --- |
| 构建 | NX 构建 jazzy_minimal 镜像 | NX | `2026-12-30-m2-nx-image-build.log` |
| 数据流 | D435 驱动与 RGB/深度数据流 | NX 容器 | `2026-12-21-m2-nx-d435-stream.log` |
| 数据流 | RPLIDAR 驱动与扫描数据流 | NX 容器 | `2026-12-30-m2-nx-rplidar-scan.log` |
| 可视化 | D435 彩色/深度样本采集 | NX 容器 | `2026-12-30-m2-nx-d435-visual.log`, `2026-12-30-m2-nx-d435-color.png`, `2026-12-30-m2-nx-d435-depth.png` |
| 可视化 | RPLIDAR 扫描样本采集 | NX 容器 | `2026-12-30-m2-nx-rplidar-visual.log`, `2026-12-30-m2-nx-rplidar-scan.csv`, `2026-12-30-m2-nx-rplidar-scan.png` |

## 2. 构建日志

| 项 | 判据 | 实测 | 状态 | 日志 |
| --- | --- | --- | --- | --- |
| 镜像构建 | 退出码 0, 镜像 arm64, 含 realsense2, rplidar_ros 与 vision_msgs 包 | 构建成功, 镜像 `jazzy_minimal:arm64`, 已安装 `ros-jazzy-realsense2-camera`, `ros-jazzy-rplidar-ros`, `ros-jazzy-vision-msgs`, 加入 Tegra 库路径 | 通过 | `2026-12-30-m2-nx-image-build.log` |

## 3. D435 驱动与 RGB/深度数据流

| 项 | 判据 | 实测 | 状态 | 日志 |
| --- | --- | --- | --- | --- |
| 驱动启动 | 启动日志含 `RealSense Node Is Up!` | RealSense ROS v4.59.1, LibRealSense v2.59.1; 识别 D435 序列号 143422073961, Product ID `0x0B07`; 输出 `RealSense Node Is Up!` | 通过 | `2026-12-21-m2-nx-d435-stream.log` |
| 彩色图像话题 | `ros2 topic list` 存在彩色图像话题 | `/camera/camera/color/image_raw` | 通过 | `2026-12-21-m2-nx-d435-stream.log` |
| 深度图像话题 | `ros2 topic list` 存在深度图像话题 | `/camera/camera/depth/image_rect_raw` | 通过 | `2026-12-21-m2-nx-d435-stream.log` |
| 彩色图像频率 | `ros2 topic hz` 平均频率大于 0 | 约 13.07 至 13.75 Hz | 通过 | `2026-12-21-m2-nx-d435-stream.log` |
| 深度图像频率 | `ros2 topic hz` 平均频率大于 0 | 约 12.68 至 13.15 Hz | 通过 | `2026-12-21-m2-nx-d435-stream.log` |

## 4. RPLIDAR 驱动与扫描数据流

| 项 | 判据 | 实测 | 状态 | 日志 |
| --- | --- | --- | --- | --- |
| 扫描话题 | `ros2 topic list` 含 `/scan` | `/scan` 存在 | 通过 | `2026-12-30-m2-nx-rplidar-scan.log` |
| 扫描频率 | `ros2 topic hz /scan` 平均频率大于 0 | 约 6.57 至 6.61 Hz | 通过 | `2026-12-30-m2-nx-rplidar-scan.log` |
| 启动日志 | 无串口打开失败 | 设备序列号 EFA79AF2C1EA9FC2A2EB92F17C743C00, 固件 1.25, 硬件版本 5, health status 0, scan mode Express, max_distance 12.0 m, 4.0K points | 通过 | `2026-12-30-m2-nx-rplidar-scan.log` |

## 5. 可视化验证

### 5.1 D435 可视化样本

| 项 | 判据 | 实测 | 状态 | 日志与样本 |
| --- | --- | --- | --- | --- |
| 彩色图像 | 输出彩色 PNG, 非全黑 | 640x480 RGB PNG, 465669 字节 | 通过 | `2026-12-30-m2-nx-d435-visual.log`, `2026-12-30-m2-nx-d435-color.png` |
| 深度图像 | 输出深度伪彩色 PNG | 640x480 RGB PNG, 88152 字节 | 通过 | `2026-12-30-m2-nx-d435-visual.log`, `2026-12-30-m2-nx-d435-depth.png` |
| 深度有效比例 | 深度有效像素比例大于 0 | 0.7014; 非零深度最小 201, 最大 65535 | 通过 | `2026-12-30-m2-nx-d435-visual.log` |

### 5.2 RPLIDAR 可视化样本

| 项 | 判据 | 实测 | 状态 | 日志与样本 |
| --- | --- | --- | --- | --- |
| 扫描 CSV | 有限距离点数大于 0 | ranges=360, finite=283, range_max=12.000 m; CSV 360 条数据行 | 通过 | `2026-12-30-m2-nx-rplidar-visual.log`, `2026-12-30-m2-nx-rplidar-scan.csv` |
| 扫描角度范围 | 有限角度跨度大于 0 | angle_min=-3.1241 rad, angle_max=3.1416 rad, finite_angle_span=6.2657 rad | 通过 | `2026-12-30-m2-nx-rplidar-visual.log` |
| 极坐标渲染图 | 输出扫描 PNG | 640x640 8-bit RGB PNG, 16973 字节 | 通过 | `2026-12-30-m2-nx-rplidar-visual.log`, `2026-12-30-m2-nx-rplidar-scan.png` |

## 6. 偏差与待办

1. RealSense 启动时出现 `rgb_camera.power_line_frequency` 超出范围参数警告与 `Depth stream start failure` 硬件通知, 但深度帧输出与可视化样本生成成功, 记为非阻断警告.
2. 语义检测节点与算法接入属于 M3.
