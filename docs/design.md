# 系统设计

本文给出研究定位, 系统架构, 关键设计决策与依据. 命令与验收见 `M<编号>/reproduction.md`, 实测数值见 `M<编号>/experiments.md`, 文献见 `references.md`.

## 1. 目标与非目标

### 1.1 一句话定位

面向资源受限平台 (TurtleBot3 + Jetson TX2 NX) 的语义驱动自主探索与事件驱动自适应巡检系统: 以 YOLO 检测结果为主动驱动信号, 构建语义增强的探索代价函数; 以事件驱动的动态任务队列替代固定巡检点列表; 以四层分层代价地图处理动态障碍; 并在下位机引入 FreeRTOS 保障从语义决策到电机控制的跨层实时性.

### 1.2 非目标

以下方向在当前平台与周期内不实现, 依据见 `references.md` 与第 9 节:

1. Gaussian Splatting 类语义 SLAM: TX2 NX 内存与算力不足.
2. 完整强化学习探索策略: 训练与调参成本高, 改用规则引擎加语义加权代价.
3. EtherCAT 完整从站: micro-ROS 加 FreeRTOS 已足以支撑实时性叙事.
4. 端侧大语言模型或视觉语言模型: TX2 NX 不适合 3B 以上参数模型.

## 2. 平台与约束

### 2.1 设备分工

| 设备 | 角色 | 关键配置 |
| --- | --- | --- |
| PC | 编码与训练 | Ubuntu 24.04 amd64, ROS 2 Jazzy, CUDA 12.9, PyTorch cu128, Ultralytics |
| NX | 原生编译与推理 | Jetson TX2 NX, JetPack 4.6.6, Ubuntu 18.04 aarch64, CUDA 10.2, TensorRT 8.2, 4GB 内存, 外接 NVMe |

选择"编码在 PC, 编译在 NX"的依据: NX 的 CPU 不适合高频编译; amd64 到 arm64 的交叉构建需 QEMU 模拟, 可信度低于原生构建; 本任务镜像体量小, 原生构建无性能压力.

### 2.2 版本锁定

NX 的 TensorRT 版本不可升级, 由两条事实推出:

1. TensorRT 10.x 要求 GPU 计算能力不低于 SM 7.5; NX 的 Pascal 为 SM 6.2, 低于门限.
2. TensorRT 11.x 不支持 Jetson; NVIDIA 迁移文档要求 Jetson 停留在其 JetPack 对应的 10.x 之前版本.

因此 NX 上 TensorRT 固定为 8.2, CUDA 固定为 10.2, 不随上游迭代改变. ONNX Runtime 在 NX 上匹配 CUDA 10.2 的版本停留在 1.5 至 1.6, 且其 TensorRT Execution Provider 要求 CUDA 11 以上, 故推理统一走 TensorRT 8.2 原生 C++ 接口.

模型资产不因引擎锁定: 训练侧导出的 ONNX 是开放格式, 可迁移; 锁定的仅是 NX 上的执行引擎.

### 2.3 容器方案

单容器: 基于 `ros:jazzy-ros-base` 的 arm64 镜像, 通过 NVIDIA runtime 挂载宿主 CUDA 10.2 与 TensorRT 8.2. 依据:

1. CUDA 与 TensorRT 的 C++ 库只依赖 glibc 与 libstdc++; 宿主库由 glibc 2.27 编译, 容器提供 glibc 2.39, 新版本向前兼容.
2. TensorRT 与 PyTorch 的 Python binding 绑定 Python 3.6 (cp36), 容器内 Python 为 3.12, 无法直接导入, 故推理层使用 C++.

单容器方案的三项前置条件已实测通过: GPU 设备与库挂载, 宿主机 TensorRT 库与头文件可用, 容器内 gcc 13 可编译链接 TensorRT 8.2. 细节见 `M1/experiments.md` 与 `troubleshooting.md`.

### 2.4 算力预算

TX2 NX 的 AI 性能约 1.33 TFLOPS. YOLOv8n 或 YOLOv11n 的 TensorRT FP16 推理在 TX2 上约 10 至 15 FPS (640x640). 设计约束:

1. 使用 nano 版本模型, 不使用 s/m 版本.
2. 检测频率降至 5 Hz (周期 200 ms), 不要求每帧检测, 以释放算力给 SLAM 与规划.
3. 跟踪采用检测框 IoU 匹配加简单卡尔曼滤波, 不使用 ByteTrack 等复杂跟踪器.

## 3. 系统架构

核心创新链条:

```text
YOLO 检测 -> 语义增强探索 -> 事件驱动任务队列 -> 分层代价地图 -> 下位机硬实时执行
```

按层次划分:

| 层次 | 职责 | 关键组件 |
| --- | --- | --- |
| 感知层 | 目标检测, 语义信息提取 | YOLOv8n/v11n TensorRT 节点, 深度投影 |
| 决策层 | 语义增强前沿选择 | 语义信息增益代价, 前沿探索 |
| 任务层 | 动态优先级队列 | 事件驱动任务管理器 |
| 导航层 | 动态障碍鲁棒导航 | 四层代价地图, Nav2 |
| 控制层 | 确定性时序 | STM32F746 + FreeRTOS + micro-ROS |

## 4. 语义驱动探索

### 4.1 机制

探索不再仅以几何前沿为驱动, 而是以语义检测结果加权. 候选前沿或候选视角的评分由几何信息增益与语义信息增益共同构成. 语义信息增益的来源是 YOLO 在已观测区域检测到的目标类别与分布, 用于优先探索"可能含有未观测目标"的区域.

实现上不完整复现策略网络, 而以规则化的语义加权代价函数替代, 参照 SeGuE 的下一最佳视角语义评分思路 [5] 与"预测信息量"思路 [4].

### 4.2 与文献的差异

现有自适应巡检多在已知环境模型上规划; 本系统在未知环境中边探索边构建任务队列, 地图与任务同步生长. 这一差异对应引言中的研究空白: 语义认知到探索决策的反馈机制尚未充分建立 [13].

## 5. 事件驱动自适应巡检

巡检计划不是预设固定点列表, 而是由 YOLO 检测事件驱动的动态优先级队列.

任务管理器状态转移:

1. 事件触发: 检测到预设巡检目标类别 (消防器材, 电箱, 阀门等), 将该位置入队, 置信度映射为初始优先级.
2. 执行后更新: 巡检点执行后按检测结果调整下次巡检间隔; 检测到异常则缩短, 正常则延长.
3. 动态干扰: 巡检点被临时占用时不取消任务, 标记"暂不可达", 待代价地图恢复后重新入队.

与自适应巡检分层框架 [7] 的关系: 本方案可视为其"全局规划加局部重规划"思想在未知环境、边探索边规划场景下的轻量化实现.

## 6. 分层代价地图

四层结构:

| 图层 | 内容 | 更新频率 | 持久性 |
| --- | --- | --- | --- |
| 静态层 | 建图得到的占据栅格 | 低频 | 永久 |
| 语义层 | YOLO 检测目标的位置与类别 | 中频 | 中期, 可衰减 |
| 动态层 | 行人, 移动物体等短期障碍 | 高频 | 短期, 数秒后衰减 |
| 时间先验层 | 历史上频繁出现动态障碍的区域 | 低频 | 长期 |

关键设计: 动态层只影响局部规划器的短期膨胀代价, 不写入全局静态地图; 行人离开后动态层代价自动衰减恢复. 时间先验层用于预测人流区域, 提前绕行. 该结构与 Time-aware Costmap [9] 及协同代价地图 [10] 的时间建模思路一致.

任务层容错: 每个巡检点设置可达性状态; Nav2 报告不可达时标记"暂不可达", 跳过当前轮次, 下一周期重新评估.

## 7. 下位机实时性

在 STM32F746 (Cortex-M7, 216 MHz) 上移植 FreeRTOS, 任务划分:

| 优先级 | 任务 | 周期或触发 |
| --- | --- | --- |
| 最高 | 电机 PWM 更新与编码器读取 | 1 kHz 定时中断 |
| 高 | 里程计解算与发布 | 100 Hz |
| 中 | micro-ROS 通信 | 事件驱动 |
| 低 | 调试与日志 | 空闲 |

通信选择 micro-ROS 而非 EtherCAT: 与 ROS 2 原生通信, 无需 EtherCAT 主站与协议栈; STM32F4 系列已有 FreeRTOS 加 micro-ROS 的搭建案例; EtherCAT 从站开发周期长. 任务优先级与确定性时序的组织方式参照 SSL 机器人固件工作 [12].

待实测指标: 控制周期抖动相对传统串口方案的降低比例. 该数值在补齐下位机实验后写入对应阶段的 `experiments.md`.

## 8. 传感器配置

### 8.1 选型

首选 RGB-D 相机, 不推荐纯 RGB 相机. 依据: YOLO 的 2D 检测框需深度信息才能投影到 3D 空间与地图坐标; 纯 RGB 检测结果只能停留在图像层面, 无法融入地图.

具体型号为 Intel RealSense D435: 深度理想范围 0.3 至 3 m, 全局快门深度, 无 IMU; 深度视场角 87x58 度, RGB 视场角 69x42 度. 室内写字楼的目标距离在 3 m 内, 满足需求. 因 D435 无 IMU, 位姿估计依赖轮式里程计与 LiDAR.

### 8.2 融合

三源融合:

1. RDLidar: 2D 占据栅格建图与前沿探索的几何基础.
2. RGB-D 相机: YOLO 检测, 语义信息, 动态目标识别.
3. 里程计: 短时位姿估计.

相机与激光雷达的外参标定是前置工作, 可用 ROS 2 的 `camera_calibration` 与 `lidar_camera_calibration`.

## 9. 路线图与评价

### 9.1 里程碑

| 编号 | 目标 | 主要产物 | 验收依据 |
| --- | --- | --- | --- |
| M1 | 环境与工具链基线 | 容器镜像, 工作区 | `M1/reproduction.md` 的部署与构建命令; `M1/revalidation.md` 的验证命令; `M1/experiments.md` 的环境验证项 |
| M2 | 语义检测节点 | YOLO TensorRT 推理节点, 检测话题 | 检测频率不低于 5 Hz, 类别与置信度可解析 |
| M3 | 语义增强探索 | 前沿选择器与语义加权代价 | 相同场景下语义覆盖不低于纯几何基线 |
| M4 | 事件驱动任务队列 | 任务管理器 | 动态增删与重排可复现, 不可达点可重入队 |
| M5 | 四层代价地图 | 自定义 costmap 图层 | 动态层衰减与恢复符合设计 |
| M6 | 下位机实时性 | FreeRTOS 固件, micro-ROS 接口 | 控制周期抖动相对基线下降 |
| M7 | 系统集成 | 端到端巡检闭环 | 未知环境中完成探索, 巡检与动态避障 |

依赖关系: M2 依赖 M1; M3 依赖 M2; M4 依赖 M2 与 M3; M5 依赖 M2; M6 与 M2 至 M5 可并行; M7 依赖 M2 至 M6.

### 9.2 系统级指标

| 指标 | 定义 | 用途 |
| --- | --- | --- |
| 几何覆盖率 | 已建图自由空间面积与真实可通行面积之比 | 探索完整性 |
| 语义覆盖率 | 已观测语义特征面积与真实语义面积之比 | 语义探索效果 |
| 平均熵 | 语义地图各单元预测熵的均值 | 语义地图质量 |
| 巡检点召回率 | 被正确观测的巡检点与真实巡检点之比 | 任务完整性 |
| 任务完成率 | 成功完成的巡检任务数与下发任务数之比 | 任务鲁棒性 |
| 成功加权路径长度 (SPL) | 成功率与最优路径长度与实际路径长度之比的乘积 | 导航效率 |
| 控制周期抖动 | 控制周期相对标称周期的偏差统计 | 实时性 |
| 检测帧率 | 每秒完成的 YOLO 推理次数 | 边缘算力 |

指标的代码实现与计算脚本随对应里程碑加入 `scripts/`, 数值写入对应阶段的 `experiments.md`.

### 9.3 实验设计

基线与对照:

实验场景: 室内写字楼或办公楼, 含走廊, 办公区与设备间; 具体面积与可重复性待确认.

1. 几何探索基线: 纯前沿探索, 无语义加权.
2. 固定巡检基线: 预设固定巡检点列表, 无事件驱动队列.
3. 代价地图基线: ROS 2 默认代价地图, 无动态层与时间先验层.
4. 控制基线: 无 FreeRTOS 的裸机循环或原始串口通信.

消融项:

1. 移除语义信息增益, 仅用几何增益.
2. 移除事件驱动更新, 固定优先级.
3. 移除动态层衰减.
4. 移除时间先验层.
5. 移除 FreeRTOS 优先级划分.

重复与统计: 仿真每个配置不少于 30 次; 实机每个配置不少于 5 次; 报告均值与标准差, 并以配对检验判断差异显著性. 具体样本量在实验前按预实验方差确定.

### 9.4 时间线

以下为经验估计, 按实际进度调整.

| 阶段 | 内容 | 预计周次 |
| --- | --- | --- |
| M1 | 环境与工具链基线 | 已完成 |
| M2 | 语义检测节点 | 2 |
| M3 | 语义增强探索 | 3 |
| M4 | 事件驱动任务队列 | 3 |
| M5 | 四层代价地图 | 3 |
| M6 | FreeRTOS 与 micro-ROS | 4 |
| M7 | 系统集成与实验 | 3 |
| 成文 | 结果整理与写作 | 2 |

M1 已按 `M1/revalidation.md` 与 `M1/experiments.md` 完成复测并归档日志. M2 至 M7 的步骤在后续阶段补充到对应 `M<编号>/reproduction.md` 与 `M<编号>/revalidation.md`, 实测值写入对应阶段的 `experiments.md`.

## 10. 假设与风险

### 10.1 假设

| 假设 | 依据 | 验证方式 | 若证伪的影响 |
| --- | --- | --- | --- |
| YOLOv8n/v11n FP16 在 TX2 上达到 10 至 15 FPS | 同类平台经验值 | 实测推理帧率 | 需降低分辨率或检测频率 |
| 5 Hz 检测足以支撑语义探索 | 探索为秒级决策 | 对照实验 | 需提高检测频率并压缩其他算子 |
| RGB-D 在 TX2 NX 的 USB 带宽可接受 | D435i 常见部署 | 实机带宽与丢帧统计 | 改用低分辨率或压缩传输 |
| micro-ROS 满足控制周期要求 | STM32F4 案例 | 抖动实测 | 退化为串口协议或局部 EtherCAT |

### 10.2 风险

| 风险 | 触发条件 | 备选 |
| --- | --- | --- |
| 算力不足导致检测与 SLAM 争用 | 推理帧率低于 5 Hz 或 SLAM 丢帧 | 降低检测频率, 缩小输入分辨率 |
| 语义投影误差大 | 检测框投影与地图目标偏差超阈值 | 增加外参标定频次, 引入深度滤波 |
| 动态层抖动 | 代价频繁跳变导致规划振荡 | 调整衰减时间常数与膨胀半径 |
| 下位机通信丢包 | micro-ROS 重传率升高 | 提高波特率或改用有线以太网 |

## 11. 术语

按八个关键词组织:

- 语义认知: Semantic SLAM, Semantic Mapping, Object-Level Semantic Map, Semantic Information Gain, Open-Vocabulary Detection, Semantic-Guided Exploration.
- 自主探索: Autonomous Exploration, Active SLAM, Frontier-Based Exploration, Next-Best-View (NBV), Semantic Active Mapping, Exploration-Exploitation Trade-off.
- 自适应规划: Adaptive Inspection Planning, Event-Driven Mission Planning, Online Replanning, Dynamic Task Queue, Priority Scheduling, Inspection Point Recall.
- 动态障碍: Dynamic Obstacle, Layered Costmap, Time-Aware Costmap, Dynamic Layer, Cost Decay, Dynamic Object Tracking, Multi-Object Tracking (MOT).
- 移动机器人巡检: Robotic Inspection, Persistent Monitoring, Patrolling, Inspection Scheduling, Task and Motion Planning (TAMP).
- 边缘 AI: Edge Inference, Edge Computing, Embedded AI, TensorRT Acceleration, Model Quantization, Real-Time Object Detection, Resource-Constrained Platform.
- 强实时性: Real-Time Operating System (RTOS), FreeRTOS, micro-ROS, Deterministic Timing, Control Period Jitter, Task Priority Assignment.
- 高鲁棒性: Robust Navigation, Robustness in Dynamic Environments, Task Fault Tolerance, Recovery Behavior, Reachability Status, Success Rate, Success weighted by Path Length (SPL).

## 12. 参考

文献按首次出现编号, 全文见 `references.md`.
