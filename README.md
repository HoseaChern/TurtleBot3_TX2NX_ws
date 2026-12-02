# TurtleBot3 TX2 NX 开发环境

[English](README_EN.md)

面向资源受限平台的语义驱动自主探索与事件驱动自适应巡检系统, 运行在 TurtleBot3 + Jetson TX2 NX 上. PC 负责编码与训练, NX 负责原生编译与推理.

## 当前状态

里程碑 M1 (环境与工具链) 已完成. 以下已实测通过: Jazzy 容器在 NX 内核 4.9.337 上运行, GPU 直通 (SM 6.2), 容器内编译链接 TensorRT 8.2, ONNX 转 engine 与推理.

## 平台

| 设备 | 角色 | 关键版本 |
| --- | --- | --- |
| PC | 编码与训练 | Ubuntu 24.04, ROS 2 Jazzy, CUDA 12.9, PyTorch cu128 |
| NX | 编译与推理 | JetPack 4.6.6, Ubuntu 18.04 aarch64, CUDA 10.2, TensorRT 8.2 |

两机点对点千兆直连 `192.168.60.0/24`, 源码与模型经 `rsync` over SSH 同步.

## 仓库地图

```text
TurtleBot3_TX2NX_ws/
├── docs/           设计, 复现, 实验, 故障, 文献
├── docker/         镜像定义 (jazzy_minimal, cuda_test)
├── experiments/    实验日志归档
├── models/         ONNX 与 TensorRT engine
├── scripts/        导出, 自检与同步脚本
└── src/            ROS 2 包
```

## 文档

- `docs/index.md`: 阅读路径与文档约定.
- `docs/design.md`: 研究定位, 架构与设计依据.
- `docs/reproduction.md`: 环境搭建, 构建与实验命令.
- `docs/experiments.md`: 实测数值与偏差.
- `docs/troubleshooting.md`: 故障与诊断.
- `docs/references.md`: 文献.
- `docs/literature.md`: 文献要点与可复用指标.

## 最短自检

在 NX 上构建镜像并确认 TensorRT 可见:

```bash
cd ~/TurtleBot3_TX2NX_ws
docker build -t jazzy_minimal:arm64 -f docker/jazzy_minimal/Dockerfile .
docker run --rm jazzy_minimal:arm64 ldconfig -p | grep nvinfer
```

完整步骤见 `docs/reproduction.md`.

## 许可证

本项目采用 Apache License 2.0, 全文见 `LICENSE`.
