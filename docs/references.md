# 硬件参考资料

本文记录与外部接口有关的硬件规格, 不涉及模块内部电路. 资料访问日期为 2026-12-17.

## [H1] NVIDIA Jetson TX2 NX System-on-Module Data Sheet

NVIDIA, *Jetson TX2 NX System-on-Module Data Sheet*, DA-10182-001, v1.5. <https://developer.nvidia.com/downloads/jetson-tx2-nx-system-module-data-sheet>

- 模块供电: `VDD_IN` 输入 5V, 模块功耗级别 15W.
- 模块对外接口由载板引出: USB 3.0 Gen1 x1 与 USB 2.0 x3, 千兆以太网 MAC, PCIe Gen2 x1+x2, UART x3.
- 外部供电与连接器形态由载板决定; 载板输入电压与连接器极性以载板手册或铭牌为准.

## [H2] 现有 Jetson TX2 NX 开发套件使用手册

Waveshare, *JETSON-TX2-NX-DEV-KIT Wiki*; Twowin, *Jetson TX2 NX 开发套件使用手册/User Guide*. <https://www.waveshare.com/wiki/JETSON-TX2-NX-DEV-KIT>, <https://twowinit.com/web/userfiles/articlefile/userguide/Jetson-tx2-nx-E5-9B-BD-E4-BA-A7-E5-A5-97-E4-BB-B6-E4-BD-BF-E7-94-A8-E6-89-8B-E5-86-8C.pdf>

- 套件外部 DC 输入: 9 至 19V 宽压, 典型功耗约 20W, 最大输入电流 5A.
- 外部接口: Gigabit Ethernet RJ45 x1; USB 3.0 Type-A x4 (共 5Gbps 带宽, 标称 5V/1A); Micro-USB x1; M.2 Key M NVMe x1; HDMI/DP 输出; 40pin GPIO.
- 19V 处于该套件 DC 输入上限, 接入前必须核实实际载板铭牌与允许输入范围.

## [H3] Intel RealSense Camera 400 Series Product Family Datasheet

Intel, *Intel RealSense Camera 400 Series Product Family Datasheet*, October 2024. <https://www.realsenseai.com/wp-content/uploads/2024/10/Intel-RealSense-D400-Series-Datasheet-October-2024.pdf>

- 型号 D435; 外部接口为 USB Type-C, 数据链路 USB 3.0.
- 供电来自 USB VBUS, 无需外部独立电源.
- 具有安装孔与机械尺寸, 线缆需支持 USB 3.0 数据传输.

## [H4] SLAMTEC RPLIDAR A1 Development Kit User Manual

SLAMTEC, *RPLIDAR A1 Development Kit User Manual*, LM108 v2.1. <https://files.seeedstudio.com/wiki/robotics/Sensor/Lidar/slamtec/LM108_SLAMTEC_rplidarkit_usermanual_A1M8_v2.1_cn.pdf>

- 开发套件由 RPLIDAR 模组, USB 适配器, 7 针通讯排线与 Micro-USB 线组成.
- 外部连接: 模组 7 针接口经配套通讯排线连接 USB 适配器, USB 适配器经 Micro-USB 线连接主机 USB.
- USB 适配器由 USB 5V 供电, 内部 CP2102 实现 UART 转 USB; 适配器侧无需另接电源.
- RPLIDAR 模组供电由适配器提供: 扫描电机典型 5V (5 至 9V), 测距核心 5V (4.9 至 5.5V); 不直接接 NX GPIO.

## [H5] ROBOTIS OpenCR1.0 与 TurtleBot3 硬件说明

ROBOTIS, *OpenCR1.0 e-Manual*; *OpenCR-Hardware* (Schematic/BOM/PCB); *TurtleBot3 Features*. <https://docs.robotis.com/docs/parts/controller/opencr10>, <https://github.com/ROBOTIS-GIT/OpenCR-Hardware>, <https://docs.robotis.com/docs/systems/turtlebot3/features/>

- OpenCR1.0 为 STM32F746ZGT6 控制板, 外部接口 USB Micro-B USB2.0, DYNAMIXEL TTL 3 针 (B3B-EH-A) x3, RS485 4 针 (B4B-EH-A) x3, UART x2, CAN x1, 10pin JTAG/SWD, Arduino 与扩展引脚.
- 外部供电: USB 5V VBUS, 或 5 至 24V 电池/SMPS 输入; 输出 12V@1A, 5V@4A, 3.3V@800mA, 12V 与 5V 总功率不超过 55W.
- 当前底盘未预留 OpenCR 独立供电支路; OpenCR 供电接口另行安排.

## [H6] Intel RealSense ROS 2 Wrapper

Intel RealSense, *realsense-ros ROS 2 Wrapper README*. <https://github.com/realsenseai/realsense-ros/>

- Ubuntu 24.04 / ROS 2 Jazzy 由 ROS 源提供 `ros-jazzy-realsense2-camera` 包.
- 启动: `ros2 launch realsense2_camera rs_launch.py`; 正常启动日志包含 `RealSense Node Is Up!`.
- 默认发布彩色与深度图像话题, Jazzy 下常见命名空间为 `/camera/camera/...`, 以 `ros2 topic list` 实际输出为准.

## [H7] ROS 2 Jazzy RPLIDAR Driver

ROS Index, *rplidar_ros package overview*. <https://index.ros.org/p/rplidar_ros/>

- ROS 2 Jazzy 源提供二进制包 `ros-jazzy-rplidar-ros` (2.1.0-4noble), 可直接 apt 安装, 无需源码构建.
- 节点可执行文件 `rplidar_composition`; 包内 launch 文件 `rplidar.launch.py` 默认串口 `/dev/ttyUSB0`, 波特率 115200 (A1/A2), 发布 `/scan` 话题 (`sensor_msgs/msg/LaserScan`).
- 可通过参数覆盖串口, 例如 `ros2 run rplidar_ros rplidar_composition --ros-args -p serial_port:=/dev/ttyUSB0 -p serial_baudrate:=115200`.
