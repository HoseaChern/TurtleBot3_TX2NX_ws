# 系统设计

本文给出最终研究目标, 当前开发基线的目标, 平台约束, 系统架构与设计依据. 命令与验收见 `M<编号>/reproduction.md`, 实测数值见 `M<编号>/experiments.md`, 文献见 `references.md`.

## 1. 目标与非目标

### 1.1 最终目标

最终目标是让机器人在未知室内环境中自主完成探索建图与巡检:

1. 机器人从无先验地图的状态出发, 一边移动一边建立二维占据栅格地图, 自主探索未知区域.
2. 探索过程中利用相机识别语义对象, 将对象类别, 地图位置与置信度记录到语义地图, 并作为探索优先级的依据.
3. 完成探索与语义建图后, 根据已记录的语义对象规划巡检任务与路线, 并自主导航执行巡检.
4. 巡检过程中具备动态障碍适应能力, 下位机保障运动控制与通信的实时性.

### 1.2 当前基线目标

当前基线完成三项能力:

1. 环境与工具链: 在 NX 上建立 ROS 2 Jazzy 容器环境, 完成 TensorRT 8.2 编译链接, ONNX 转 engine 与 GPU 推理验证.
2. 传感器外部接口: 打通 D435 相机与 RPLIDAR 的硬件外部接口, 验证彩色, 深度与激光扫描数据流.
3. 语义检测节点: 基于 YOLOv8n TensorRT 实现图像目标检测.
   - 输入: 订阅彩色图像话题, 将图像 letterbox 缩放到 640x640, 填充值 114, 记录缩放比例与偏移; 转 RGB 并归一化到 [0, 1], 按 NCHW 排列为 1x3x640x640 输入张量.
   - 推理: 加载 TensorRT 8.2 FP16 engine, 输入张量 `images` 为 1x3x640x640, 输出张量 `output0` 为 1x84x8400.
   - 后处理: 前 4 维解码边界框中心与宽高, 后 80 维取最大类别分数; 丢弃低于 `confidence_threshold` 的候选, 按 `nms_iou_threshold` 做 NMS 并限制 `max_detections`; 将边界框反变换到原图像素坐标.
   - 输出: 发布 `/semantic_detector/detections` (`vision_msgs/msg/Detection2DArray`), 包含类别编号, 置信度与边界框中心/尺寸, 检测频率不低于 5 Hz; 同时在 `/semantic_detector/annotated_image` 发布叠加检测框与类别/置信度标签的标注图像.
   - 参数: `engine_path`, `input_topic`, `output_topic`, `annotated_topic`, `confidence_threshold`, `nms_iou_threshold`, `max_detections`.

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
2. 检测频率目标不低于 5 Hz (周期 200 ms), 以平衡检测实时性与 NX 算力占用.
3. 预处理与后处理采用 OpenCV 与 CPU 实现, 避免引入额外推理依赖.

## 3. 系统架构

当前基线按三层组织:

| 层次 | 职责 | 关键组件 |
| --- | --- | --- |
| 环境层 | 容器运行时与 GPU/TensorRT 访问 | `jazzy_minimal:arm64`, NVIDIA runtime, 宿主 CUDA/TensorRT 挂载 |
| 传感器层 | 相机与激光雷达数据流接入 | D435 RealSense 驱动, RPLIDAR 驱动, 可视化采集脚本 |
| 检测层 | 图像目标检测与标注输出 | YOLOv8n TensorRT 节点, `/semantic_detector/detections`, `/semantic_detector/annotated_image` |

## 4. 传感器配置

### 4.1 选型

首选 RGB-D 相机, 不推荐纯 RGB 相机. 依据: YOLO 的 2D 检测框需深度信息才能投影到 3D 空间与地图坐标; 纯 RGB 检测结果只能停留在图像层面.

具体型号为 Intel RealSense D435: 深度理想范围 0.3 至 3 m, 全局快门深度, 无 IMU; 深度视场角 87x58 度, RGB 视场角 69x42 度. 室内写字楼的目标距离在 3 m 内, 满足需求.

### 4.2 数据融合现状

1. RPLIDAR: 提供二维激光扫描数据流, 已验证 `/scan` 话题与频率.
2. D435: 提供彩色图像与深度图像数据流, 已验证彩色与深度话题及可视化样本.
3. 当前阶段只验证上述传感器数据流与检测节点接口, 不进行相机与激光雷达外参标定.

## 5. 路线图与评价

### 5.1 里程碑

| 编号 | 目标 | 主要产物 | 验收依据 |
| --- | --- | --- | --- |
| M1 | 环境与工具链基线 | 容器镜像, 工作区 | `M1/reproduction.md` 的部署与构建命令; `M1/revalidation.md` 的验证命令; `M1/experiments.md` 的环境验证项 |
| M2 | 上位机与传感器硬件外部接口 | 外部接口连接, D435 与 RPLIDAR 驱动数据流日志 | `M2/reproduction.md` 的驱动与数据交换实验通过并归档日志到 `M2/experiments.md` |
| M3 | 语义检测节点 | YOLO TensorRT 推理节点, 检测与标注话题 | 检测频率不低于 5 Hz, 类别与置信度可解析, 标注图像输出通过 |

依赖关系: M2 依赖 M1; M3 依赖 M2.

### 5.2 系统级指标

| 指标 | 定义 | 用途 |
| --- | --- | --- |
| 检测帧率 | 每秒完成的 YOLO 推理次数 | 边缘算力 |

指标的代码实现与计算脚本随对应阶段加入 `scripts/`, 数值写入对应阶段的 `experiments.md`.

### 5.3 时间线

| 阶段 | 内容 | 状态 |
| --- | --- | --- |
| M1 | 环境与工具链基线 | 已完成 |
| M2 | 上位机与传感器硬件外部接口 | 已完成 |
| M3 | 语义检测节点 | 已完成 |

M1 已按 `M1/revalidation.md` 与 `M1/experiments.md` 完成复测并归档日志; M2 与 M3 已按各自 `reproduction.md` 执行并归档日志到 `experiments/logs/M2/` 与 `experiments/logs/M3/`.

## 6. 假设与风险

### 6.1 假设

| 假设 | 依据 | 验证方式 | 若证伪的影响 |
| --- | --- | --- | --- |
| YOLOv8n/v11n FP16 在 TX2 上达到 10 至 15 FPS | 同类平台经验值 | 实测推理帧率 | 需降低分辨率或检测频率 |
| RGB-D 在 TX2 NX 的 USB 带宽可接受 | D435 常见部署 | 实机带宽与丢帧统计 | 改用低分辨率或压缩传输 |

### 6.2 风险

| 风险 | 触发条件 | 备选 |
| --- | --- | --- |
| 算力不足导致检测帧率下降 | 推理帧率低于 5 Hz | 降低检测频率, 缩小输入分辨率 |
| D435 数据流丢帧 | 彩色或深度话题频率明显下降 | 降低分辨率, 更换连接线或接口 |

## 7. 术语

- 边缘 AI: Edge Inference, Edge Computing, Embedded AI, TensorRT Acceleration, Model Quantization, Real-Time Object Detection, Resource-Constrained Platform.
- 语义检测: Object Detection, Bounding Box, Confidence Score, Class ID, TensorRT Engine, ONNX.

## 8. 参考

文献与硬件器件资料见 `references.md`.
