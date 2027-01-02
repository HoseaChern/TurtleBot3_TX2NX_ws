# 参考文献

文献与硬件资料按编号排列.

## [1] 面向动态环境的巡检机器人轻量级语义视觉 SLAM 框架

H. Yu, Y. Li, L. Xiao, and J. Zhou, "A lightweight semantic visual simultaneous localization and mapping framework for inspection robots in dynamic environments," *Journal of Electronics & Information Technology*, vol. 47, no. 10, pp. 3979-3992, 2025, doi: 10.11999/JEIT250301.

- 方法: 在 ORB-SLAM3 跟踪线程中集成轻量语义分割网络 DHSR-YOLOSeg, 该网络基于 YOLOv11n-seg, 引入 DyCANet, DynamicConv 与 RSCS Head, 并使用语义掩码剔除动态特征点.
- 实验: 在 COCO 与 KITTI 上, 与 Mask R-CNN, YOLOv5n-seg, YOLOv8n-seg, YOLOv11n-seg, DynaSLAM 与 DS-SLAM 对比.
- 指标: 参数量, GFLOPs, mAP50, 推理帧率, 轨迹 RMSE 与每帧处理时间.
- 关键数值: 参数量 1.45M, 较 YOLOv11n-seg 降低 48.9%; GFLOPs 4.49; mAP50 0.51; KITTI 帧率 60.19 FPS; 平均 RMSE 较 ORB-SLAM3 降低 8.78%; 每帧处理时间 48.86 ms.

## [2] Build Once, Monitor Continuously: Persistent Semantic Mapping via Autonomous Exploration and Open-Vocabulary Object Updates

S. H. Allu, I. Kadosh, T. Summers, and Y. Xiang, "Build once, monitor continuously: Persistent semantic mapping via autonomous exploration and open-vocabulary object updates," in *Proc. IROS 2026 WORLDS Workshop*, 2026, arXiv:2409.15493.

- 方法: 两阶段系统. 第一阶段使用带动态搜索窗口的前沿探索 (DWFE) 与 GMapping 构建 2D 占据栅格; 第二阶段在已建图上使用 AMCL 重定位, 以开放词汇检测 GroundingDINO 与可提示分割 MobileSAM 构建语义物体图, 并按类别与距离关联规则更新语义层.
- 关键数值: 环境 A 探索 2250 poses, 历时 150min, 重访 35min; 环境 B 212 poses, 历时 4min, 重访 2min; F1 约 0.75 至 1.0; 与 Khronos 对比, 21 FPS 时为 86 对 87, 30 FPS 时为 79 对 3.
- 结论: 几何建图一次与语义层轻量更新分离的结构对应持续巡检语义更新; 其关联阈值 0.7m 与检测阈值 0.75 可作为参数起点; 其纯几何前沿探索可作为语义增强探索的对照基线.

## [3] SlideSLAM: Sparse, Lightweight, Decentralized Metric-Semantic SLAM for Multirobot Navigation

X. Liu, J. Lei, A. Prabhu, Y. Tao, I. Spasojevic, P. Chaudhari, N. Atanasov, and V. Kumar, "SlideSLAM: Sparse, lightweight, decentralized metric-semantic SLAM for multirobot navigation," *IEEE Transactions on Robotics*, vol. 41, pp. 6529-6548, 2025, doi: 10.1109/TRO.2025.3629786.

- 方法: 实时去中心化度量-语义 SLAM, 异构机器人团队协作构建物体级度量-语义地图.
- 结论: 稀疏物体级语义表示可降低语义地图维护开销; 该工作将语义信息用于位姿与回环, 与语义驱动探索的用途不同, 可作为语义地图表示方式的参考.

## [4] Understanding while Exploring: Semantics-driven Active Mapping

L. Chen, H. Zhan, H. Yin, Y. Xu, and P. Mordohai, "Understanding while exploring: Semantics-driven active mapping," in *Advances in Neural Information Processing Systems (NeurIPS)*, 2025, arXiv:2506.00225.

- 方法: 主动语义建图框架; 在执行前预测潜在观测的信息量, 使机器人策略性选择最有益视角.
- 结论: 预测信息量的思路可简化为语义信息增益函数, 无需完整复现复杂策略网络.

## [5] SeGuE: Semantic Guided Exploration for Mobile Robots

C. Simons, A. Samanta, A. K. Roy-Chowdhury, and K. Karydis, "SeGuE: Semantic guided exploration for mobile robots," in *Proc. 2025 IEEE 21st International Conference on Automation Science and Engineering (CASE)*, 2025, pp. 2254-2259, doi: 10.1109/CASE58245.2025.11163756. arXiv:2504.03629.

- 方法: 下一最佳视角语义探索; 使用语义特征的预测熵与归一化项构造评分 $s(x)=H(g(x))/H(\mathcal{U}(M))$, 结合可见性掩码与特征收敛跟踪; 采用均匀与重要性两种位姿采样.
- 指标: 语义地图覆盖率, 平均熵; 与前沿探索, RRG-NBV 与 No Score 基线对比.
- 结论: 语义评分公式与覆盖率, 平均熵指标可直接借用, 是语义增强探索的相近参照; 其计算平台算力高于 TX2 NX, 需要评估实时性.

## [6] SEA: Semantic Map Prediction for Active Exploration of Uncertain Areas

H. Ding, X. Liang, Y. Fang, Y. Wu, J. Shi, J. Huo, W. Li, J. Wu, Y.-K. Lai, and Y. Gao, "SEA: Semantic map prediction for active exploration of uncertain areas," arXiv:2510.19766, 2025.

- 方法: 语义地图预测与分层强化学习 (SAC) 探索; 进行局部地图补全与置信度估计, 以预测与实际的差异引导探索.
- 结论: 预测不确定区域的思想可用规则或信息增益替代强化学习实现; 其 ASC 类指标可作为探索覆盖度评价的参考.

## [7] An Adaptive Inspection Planning Approach Towards Routine Monitoring in Uncertain Environments

V. Kottayam Viswanathan, Y. Bai, S. Fredriksson, S. Satpute, C. Kanellakis, and G. Nikolakopoulos, "An adaptive inspection planning approach towards routine monitoring in uncertain environments," in *Proc. IEEE International Conference on Robotics and Automation (ICRA)*, 2026, arXiv:2510.24554.

- 方法: 分层巡检框架; 基于历史地图生成全局视点计划; 使用实时点云进行局部视点重规划; 以 Fréchet 距离度量全局路径与局部路径偏差, 超过阈值 $\Gamma_t$ 时触发重规划; 使用 SA-TSP 对视点排序.
- 结论: 全局计划加局部重规划的结构与 Fréchet 偏差判据可用于任务队列可达性重评估; 该场景基于已知先验地图, 与未知环境中的边探索边规划构成差异.

## [8] Time-bounded planning with uncertain task duration distributions

M. Staniaszek, L. Brudermüller, Y. You, R. Bhattacharyya, B. Lacerda, and N. Hawes, "Time-bounded planning with uncertain task duration distributions," *Robotics and Autonomous Systems*, vol. 186, p. 104926, 2025, doi: 10.1016/j.robot.2025.104926.

- 方法: 在时间约束下处理不确定任务持续时间分布, 对多个位置进行奖励收集规划.
- 价值: 任务队列存在时间窗或耗时不确定时, 可借鉴其不确定性建模方法处理优先级与重试策略.

## [9] Time-aware Costmap for Smoother and Less Disruptive AMR Navigation With ROS 2

J. Chae, H. Seo, S. Lee, and K.-J. Park, "Time-aware costmap for smoother and less disruptive AMR navigation with ROS 2," *International Journal of Control, Automation and Systems*, vol. 23, no. 12, 2025, doi: 10.1007/s12555-025-0558-8.

- 方法: 利用动态障碍频繁占据区域的信息, 以自定义图层插件形式集成到全局代价地图中.
- 结论: 时间感知图层可移植到分层代价地图的时间先验层设计.

## [10] From issues to routes: A cooperative costmap with lifelong learning for Multi-AMR navigation

J. Chae, S. Lee, H. Seo, and K.-J. Park, "From issues to routes: A cooperative costmap with lifelong learning for multi-AMR navigation," *Journal of Industrial Information Integration*, vol. 48, 2025, doi: 10.1016/j.jii.2025.100941.

- 方法: 多 AMR 路径规划框架, 基于协同代价地图与终身学习; 建模障碍物时间影响, 支持预测性路径规划.
- 关键数值: 仿真中任务吞吐量提升最高 18.0%, 平均旅行时间减少最高 30.1%.
- 结论: 区分持久障碍与临时障碍并做预测性路径规划的思路可用于动态层与时间先验层设计.

## [11] Online Robot Navigation and Manipulation with Distilled Vision-Language Models

K. Liu, X. Zheng, C. Wang, H. Wang, M. Liu, and K. Tang, "Online robot navigation and manipulation with distilled vision-language models," in *Proc. 2024 IEEE International Conference on Robotics and Automation (ICRA)*, 2024, arXiv:2401.17083.

- 方法: 通过蒸馏策略在 NVIDIA TX2 或 Xavier NX 等边缘设备上实现轻量化推理, 用于自主导航.
- 价值: 面向 TX2/Xavier NX 的轻量化推理与部署经验可用于 YOLO TensorRT 部署与边缘算力分配.

## [12] Implementation of Firmware Based on Real-Time Operating System for Small Size League Robot

A. Freiberger, M. R. O. A. Maximo, and D. Loubach, "Implementation of firmware based on real-time operating system for small size league robot," in *Proc. 2024 Brazilian Symp. Robotics (SBR) and 2024 Workshop on Robotics in Education (WRE)*, 2024, pp. 133-138.

- 方法: 在 STM32H753BI 上使用 FreeRTOS, CMSIS V2, 抢占式调度, 1 ms tick, 固定优先级与 8 个任务; PI 速度环在编码器反馈下为 1 kHz, 在霍尔反馈下为 200 Hz; 踢球放电 4 ms, 冷却 2.5 至 3 s.
- 价值: 任务优先级划分, 确定性时序保障与故障处理组织方式可作为下位机固件设计参考.

## [13] 复杂空间机器人自主测绘的现状与挑战

B. Yang, J. Li, and Q. Li, "Autonomous robotic mapping for complex spaces: Progress, challenges and future perspectives," (in Chinese) *Geomatics and Information Science of Wuhan University*, vol. 51, no. 9, pp. 1878-1890, 2026, doi: 10.13203/j.whugis20260282.

- 方法: 综述研究; 构建高质量三维观测, 空间与语义地图构建, 认知反馈决策的闭环体系; 从观测质量控制, 建图与语义认知, 协同驱动探索三方面梳理.
- 结论: 语义理解多作为地图标注, 尚未有效反馈至探索决策与任务级路径规划; 几何建图与语义认知融合不足.
- 价值: 该综述指出语义反馈探索的缺口, 可作为研究空白判断与创新点定位的依据.

## 硬件器件参考

本节的硬件资料只记录与外部接口有关的规格, 不涉及模块内部电路. 资料访问日期为 2026-12-17.

### [H1] NVIDIA Jetson TX2 NX System-on-Module Data Sheet

NVIDIA, *Jetson TX2 NX System-on-Module Data Sheet*, DA-10182-001, v1.5. <https://developer.nvidia.com/downloads/jetson-tx2-nx-system-module-data-sheet>

- 模块供电: `VDD_IN` 输入 5V, 模块功耗级别 15W.
- 模块对外接口由载板引出: USB 3.0 Gen1 x1 与 USB 2.0 x3, 千兆以太网 MAC, PCIe Gen2 x1+x2, UART x3.
- 外部供电与连接器形态由载板决定; 载板输入电压与连接器极性以载板手册或铭牌为准.

### [H2] 现有 Jetson TX2 NX 开发套件使用手册

Waveshare, *JETSON-TX2-NX-DEV-KIT Wiki*; Twowin, *Jetson TX2 NX 开发套件使用手册/User Guide*. <https://www.waveshare.com/wiki/JETSON-TX2-NX-DEV-KIT>, <https://twowinit.com/web/userfiles/articlefile/userguide/Jetson-tx2-nx-E5-9B-BD-E4-BA-A7-E5-A5-97-E4-BB-B6-E4-BD-BF-E7-94-A8-E6-89-8B-E5-86-8C.pdf>

- 套件外部 DC 输入: 9 至 19V 宽压, 典型功耗约 20W, 最大输入电流 5A.
- 外部接口: Gigabit Ethernet RJ45 x1; USB 3.0 Type-A x4 (共 5Gbps 带宽, 标称 5V/1A); Micro-USB x1; M.2 Key M NVMe x1; HDMI/DP 输出; 40pin GPIO.
- 19V 处于该套件 DC 输入上限, 接入前必须核实实际载板铭牌与允许输入范围.

### [H3] Intel RealSense Camera 400 Series Product Family Datasheet

Intel, *Intel RealSense Camera 400 Series Product Family Datasheet*, October 2024. <https://www.realsenseai.com/wp-content/uploads/2024/10/Intel-RealSense-D400-Series-Datasheet-October-2024.pdf>

- 型号 D435; 外部接口为 USB Type-C, 数据链路 USB 3.0.
- 供电来自 USB VBUS, 无需外部独立电源.
- 具有安装孔与机械尺寸, 线缆需支持 USB 3.0 数据传输.

### [H4] SLAMTEC RPLIDAR A1 Development Kit User Manual

SLAMTEC, *RPLIDAR A1 Development Kit User Manual*, LM108 v2.1. <https://files.seeedstudio.com/wiki/robotics/Sensor/Lidar/slamtec/LM108_SLAMTEC_rplidarkit_usermanual_A1M8_v2.1_cn.pdf>

- 开发套件由 RPLIDAR 模组, USB 适配器, 7 针通讯排线与 Micro-USB 线组成.
- 外部连接: 模组 7 针接口经配套通讯排线连接 USB 适配器, USB 适配器经 Micro-USB 线连接主机 USB.
- USB 适配器由 USB 5V 供电, 内部 CP2102 实现 UART 转 USB; 适配器侧无需另接电源.
- RPLIDAR 模组供电由适配器提供: 扫描电机典型 5V (5 至 9V), 测距核心 5V (4.9 至 5.5V); 不直接接 NX GPIO.

### [H5] ROBOTIS OpenCR1.0 与 TurtleBot3 硬件说明

ROBOTIS, *OpenCR1.0 e-Manual*; *OpenCR-Hardware* (Schematic/BOM/PCB); *TurtleBot3 Features*. <https://docs.robotis.com/docs/parts/controller/opencr10>, <https://github.com/ROBOTIS-GIT/OpenCR-Hardware>, <https://docs.robotis.com/docs/systems/turtlebot3/features/>

- OpenCR1.0 为 STM32F746ZGT6 控制板, 外部接口 USB Micro-B USB2.0, DYNAMIXEL TTL 3 针 (B3B-EH-A) x3, RS485 4 针 (B4B-EH-A) x3, UART x2, CAN x1, 10pin JTAG/SWD, Arduino 与扩展引脚.
- 外部供电: USB 5V VBUS, 或 5 至 24V 电池/SMPS 输入; 输出 12V@1A, 5V@4A, 3.3V@800mA, 12V 与 5V 总功率不超过 55W.
- 当前底盘未预留 OpenCR 独立供电支路; OpenCR 供电接口另行安排.

### [H6] Intel RealSense ROS 2 Wrapper

Intel RealSense, *realsense-ros ROS 2 Wrapper README*. <https://github.com/realsenseai/realsense-ros/>

- Ubuntu 24.04 / ROS 2 Jazzy 由 ROS 源提供 `ros-jazzy-realsense2-camera` 包.
- 启动: `ros2 launch realsense2_camera rs_launch.py`; 正常启动日志包含 `RealSense Node Is Up!`.
- 默认发布彩色与深度图像话题, Jazzy 下常见命名空间为 `/camera/camera/...`, 以 `ros2 topic list` 实际输出为准.

### [H7] ROS 2 Jazzy RPLIDAR Driver

ROS Index, *rplidar_ros package overview*. <https://index.ros.org/p/rplidar_ros/>

- ROS 2 Jazzy 源提供二进制包 `ros-jazzy-rplidar-ros` (2.1.0-4noble), 可直接 apt 安装, 无需源码构建.
- 节点可执行文件 `rplidar_composition`; 包内 launch 文件 `rplidar.launch.py` 默认串口 `/dev/ttyUSB0`, 波特率 115200 (A1/A2), 发布 `/scan` 话题 (`sensor_msgs/msg/LaserScan`).
- 可通过参数覆盖串口, 例如 `ros2 run rplidar_ros rplidar_composition --ros-args -p serial_port:=/dev/ttyUSB0 -p serial_baudrate:=115200`.

## 仿真, 导航与视觉工具资料

访问日期: 2027-01-02.

### [S1] Gazebo Sim Harmonic: 资源查找与模型插入

Gazebo, *Finding resources*, *SDF worlds*, *Model insertion*. <https://gazebosim.org/api/sim/9/resources.html>, <https://github.com/gazebosim/docs/blob/master/harmonic/sdf_worlds.md>, <https://github.com/gazebosim/docs/blob/master/harmonic/Model_insertion_fuel.md>

- 模型 URI 先查 `GZ_SIM_RESOURCE_PATH`, 再查当前路径与绝对路径, 最后查 Gazebo Fuel 缓存与服务器.
- `model://<name>` 由 `GZ_SIM_RESOURCE_PATH` 解析; 本地模型目录的父目录需要加入该变量.
- Fuel 模型可以在线 `<include>` URL, 也可以下载到本地后用 `model://` 引用.
- PBR 贴图路径应由本地资源路径解析, 不依赖运行时网络.

### [S2] Gazebo Fuel Tools

Gazebo, *fuel_tools*. <https://gazebosim.org/libs/fuel_tools/>

- `gz fuel download -u <fuel-url> -v <version>` 可下载指定版本模型; 默认使用 Fuel 缓存.
- 模型文件由 Fuel 服务器与版本标识定位, 可将下载结果整理进项目本地资源目录后离线引用.

### [S3] Gazebo Sim: 从 Gazebo Classic 迁移 SDF

Gazebo, *Migration from Gazebo classic: SDF*. <https://gazebosim.org/api/sim/10/migrationsdf.html>

- Gazebo Harmonic 不直接支持 Gazebo Classic 的 `.material` 脚本; 任意 OGRE 材质脚本不保证生效.
- PBR 材质使用 `<material><pbr><metal>` 下的 `albedo_map`, `normal_map`, `roughness_map`, `metalness_map` 等贴图标签.
- 网格贴图可嵌入 OBJ+MTL 或 COLLADA; 基本几何体可使用 SDF PBR 标签.

### [S4] SDFormat Scene 与 Sky

SDFormat, *scene*. <https://sdformat.org/spec/1.12/scene/>

- `<scene><sky><cubemap_uri>` 可指定天空盒 cubemap, 文件类型通常为 `.dds`.

### [S5] ROBOTIS TurtleBot3 仿真与 ROS 2 Jazzy 支持

ROBOTIS, *TurtleBot3 Simulation*, *turtlebot3_simulations*. <https://emanual.robotis.com/docs/en/platform/turtlebot3/simulation/>, <https://github.com/ROBOTIS-GIT/turtlebot3_simulations>

- TurtleBot3 在 Jazzy 版本支持 Gazebo Sim Harmonic; `turtlebot3_gazebo` 的 jazzy 发行版为 2.3.7-1.
- 仿真模型与环境变量 `TURTLEBOT3_MODEL` 关联, 用于选择 TurtleBot3 型号.

### [S6] Nav2 Jazzy: Costmap 2D 与 Collision Monitor

Nav2, *Costmap 2D*, *Collision Monitor Node*. <https://docs.nav2.org/jazzy/configuration_and_development/configuration_guide/core_servers/costmap_2d/>, <https://docs.nav2.org/jazzy/configuration_and_development/configuration_guide/core_servers/collision_monitor/configuring_collision_monitor_node/>

- Costmap 2D 默认插件为 `static_layer`, `obstacle_layer`, `inflation_layer`; 可加入 `voxel_layer` 等插件, 组合方式由 `plugins` 参数决定.
- `obstacle_layer` 可配置 mark 与 clearing; `voxel_layer` 可接收点云并投影到代价地图.
- Collision Monitor 独立于代价地图与轨迹规划器, 支持 `stop`, `slowdown`, `limit`, `approach` 模型, 输入支持 LaserScan, PointCloud2 与 Range.
- Collision Monitor 是 CPU 层安全处理, 不等同于硬实时安全认证.

### [S7] Poly Haven

Poly Haven. <https://polyhaven.com/>

- 提供 CC0 HDRI, PBR 贴图与模型; 单个资产许可证以资产页面为准.

### [S8] ambientCG

ambientCG. <https://ambientcg.com/>

- 提供 CC0 PBR 材质贴图, 包含 albedo, normal, roughness, metalness 等通道; 单个资产许可证以页面为准.

### [S9] Ultralytics YOLOv8

Ultralytics, *YOLOv8*. <https://docs.ultralytics.com/models/yolov8/>

- YOLOv8 支持自定义类别训练与 ONNX 导出; 当前 COCO 预训练权重只覆盖 COCO 80 类.

## 来源图谱与覆盖

核对方式: 2027-01-02 通过 `curl` 读取 [2], [4], [5], [7] 的 arXiv 摘要与 HTML 关键章节, 读取 [S1] 至 [S9] 的官方文档或项目页面; [9], [10] 只取得 Crossref 元数据, 未取得摘要或全文. [1], [3], [6], [8], [11] 至 [13] 只保留已有条目摘要, 未用于定量判据.

| 来源 | 层级 | 支撑的结论或设计 | 一致或冲突 | 未覆盖与处理 |
| --- | --- | --- | --- | --- |
| [2] | 同行评议/arXiv 预印本 | 两阶段分离几何建图与语义建图; 类别加质心距离关联; 对象图; 视野内更新; 对象级 F1 0.75 至 0.87 | 与 [5] 一致: 语义不确定性需要显式处理; 与 YOLO 约束冲突: [2] 使用开放词汇 GroundingDINO 与 MobileSAM, 本方案改用项目类别微调 YOLOv8n | 未在 TX2 NX 上验证; 开源词汇能力不采用 |
| [4] | arXiv 预印本 | 观测前评估信息量; 语义与几何不确定性共同驱动主动建图 | 与 [5] 一致: 不确定性可驱动探索 | 3DGS 计算量不适合 NX, 只借用思想, 不采用实现 |
| [5] | 同行评议/arXiv 预印本 | 语义预测熵, 可见性掩码, 特征收敛后停止计分; 仿真与实机结果 | 与 [2] 一致: 关联与不确定性影响语义地图质量; 与 NX 约束冲突: 使用 DinoV2 与 RTX 3090/3060, 本方案仅借用收敛思想 | 未在 TX2 NX 上验证; YOLO 置信度与观测次数仅作为证据饱和度的代理, 需 M5 实测 |
| [7] | 同行评议/arXiv 预印本 | 全局视点规划加局部重规划; 任务排序可加入其他准则; 不可达任务更新顺序 | 与 [2] 一致: 地图与当前观测分离; 与当前平台差异: Spot, 3D 矿山, nMPC | 二维栅格与动态代价地图层仍需 M6 验证 |
| [9], [10] | 同行评议 | 动态障碍时间信息与代价地图层 | 与本方案时间持久层思路一致 | 无公开摘要, 未核对原文方法; 作为设计动机, 不作为实现依据 |
| [S1] 至 [S4] | 官方规范/文档 | Gazebo 资源查找, Fuel 下载, PBR 材质与 sky cubemap | 与 [S5] 兼容 | 未验证所有第三方资产许可证, 由 M4 manifest 逐个记录 |
| [S5] | 官方文档/项目 | TurtleBot3 Jazzy 支持 Gazebo Harmonic, `turtlebot3_gazebo` 2.3.7-1 | 与 [S1] 至 [S4] 兼容 | 未在本机安装验证, 由 M4 环境日志核对 |
| [S6] | 官方文档 | Costmap 插件列表, `voxel_layer`, Collision Monitor 模型与输入 | 与 [7] 的全局加局部结构一致 | 未在 TX2 NX 上测性能, 由 M6 预算测量 |
| [S7], [S8] | 资产来源 | CC0 贴图与 HDRI 使用与许可证记录 | 兼容 | 单个资产许可证仍需 manifest 记录 |
| [S9] | 官方文档 | YOLOv8 自定义训练与 ONNX 导出; COCO 预训练仅 80 类 | 与 `door`, `bookshelf` 需微调的结论一致 | 未验证自定义数据指标, 由 M5 与 M8 实测 |

覆盖缺口: 未逐篇阅读 [1], [3], [6], [8], [11] 至 [13] 全文; [9], [10] 未取得摘要; 未在目标 PC 与 NX 上运行 Gazebo, Nav2, YOLO 微调或数据集训练. 上述缺口不作为已实现结论, 在 M4 至 M9 的对应实验中验证.
