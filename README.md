# TurtleBot3 TX2 NX 开发环境

[English](README_EN.md)

TurtleBot3 与 Jetson TX2 NX 的开发基线. PC 负责编码与训练, NX 负责原生编译与推理. 当前完成 M1 至 M3: 运行环境与 TensorRT 工具链, D435 与 RPLIDAR 数据流接入, YOLOv8n 语义检测节点.

当前范围只到感知层. 最终目标中的底盘运动控制, 定位与建图, 语义地图, 自主探索, 巡检规划导航与动态障碍处理尚未实现, 具体差距见 `docs/design.md` 第 1.2 节.

## 当前状态

| 阶段 | 状态 | 依据 |
| --- | --- | --- |
| M1 环境与工具链基线 | 已完成 | `docs/M1/experiments.md` |
| M2 上位机与传感器硬件外部接口 | 已完成 | `docs/M2/experiments.md` |
| M3 语义检测节点 | 已完成 | `docs/M3/experiments.md` |

## 平台

| 设备 | 角色 | 关键版本 |
| --- | --- | --- |
| PC | 编码与训练 | Ubuntu 24.04, ROS 2 Jazzy, CUDA 12.9, PyTorch cu128 |
| NX | 编译与推理 | JetPack 4.6.6, Ubuntu 18.04 aarch64, CUDA 10.2, TensorRT 8.2 |

两机点对点千兆直连 `192.168.60.0/24`, 源码与模型经 `rsync` over SSH 同步.

## 仓库地图

```text
TurtleBot3_TX2NX_ws/
├── docs/           设计, 各阶段复现, 实验, 故障, 文献
├── docker/         镜像定义 (jazzy_minimal, cuda_test)
├── experiments/    临时运行输出 run/ 与归档日志 logs/
├── models/         ONNX 模型; TensorRT engine 在 NX 本地生成
├── scripts/        导出, 样本采集与自检脚本
└── src/            ROS 2 包 (minimal_test, semantic_detector)
```

## 文档

阅读顺序见 `docs/index.md`. 文档入口:

- `docs/design.md`: 目标, 范围, 模型与判据.
- `docs/M<编号>/reproduction.md`: 各阶段复现步骤; M1 另含 `revalidation.md`.
- `docs/M<编号>/experiments.md`: 各阶段实测结果, 偏差与日志索引.
- `docs/M4/reproduction.md`: M4 仿真基础复现.
- `docs/M5/reproduction.md` 至 `docs/M9/reproduction.md`: 后续阶段复现; 完整计划见 `docs/design.md` 第 5 节.
- `docs/troubleshooting.md`, `docs/references.md`: 故障与参考资料.

## 最短复现路径

在已完成 M1 至 M3 部署的环境上, 按依赖顺序执行:

1. 按 `docs/M1/revalidation.md` 验证 M1 环境, 完成后执行第 5.2 节临时镜像清理.
2. 按 `docs/M2/reproduction.md` 的 M2.5 节验证传感器数据流并采集样本, 完成后执行 M2.6 节临时镜像清理.
3. 按 `docs/M3/reproduction.md` 的 M3.3 与 M3.4 节编译检测节点并执行联合实验; 执行过镜像重建时再执行 M3.6 节清理.

首次部署从 `docs/M1/reproduction.md` 开始, 再依次执行 M2 与 M3 复现步骤.

## 许可证

本项目采用 Apache License 2.0, 全文见 `LICENSE`.
