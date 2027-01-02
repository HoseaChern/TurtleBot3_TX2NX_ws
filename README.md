# TurtleBot3 TX2 NX 开发环境

[English](README_EN.md)

TurtleBot3 + Jetson TX2 NX 开发与验证基线: 当前完成环境与工具链, 传感器硬件外部接口与语义检测节点. PC 负责编码与训练, NX 负责原生编译与推理.

## 当前状态

里程碑 M1 (环境与工具链基线) 已完成并按新日志规范归档验证日志: Jazzy 容器, GPU 直通, TensorRT 8.2 编译链接, ONNX 转 engine 与推理验证均通过, 实测见 `docs/M1/experiments.md`. 当前 M2 已完成镜像构建与 D435/RPLIDAR 数据流及可视化验证; M3 语义检测节点已完成构建与联合实验验收, 节点启动, 检测话题, 字段解析, 检测频率与标注图像均通过.

## 平台

| 设备 | 角色 | 关键版本 |
| --- | --- | --- |
| PC | 编码与训练 | Ubuntu 24.04, ROS 2 Jazzy, CUDA 12.9, PyTorch cu128 |
| NX | 编译与推理 | JetPack 4.6.6, Ubuntu 18.04 aarch64, CUDA 10.2, TensorRT 8.2 |

两机点对点千兆直连 `192.168.60.0/24`, 源码与模型经 `rsync` over SSH 同步.

## 仓库地图

```text
TurtleBot3_TX2NX_ws/
├── docs/           设计, 分阶段复现与实验, 故障, 文献
├── docker/         镜像定义 (jazzy_minimal, cuda_test)
├── experiments/    临时运行输出 run/ 与归档日志 logs/
├── models/         ONNX 与 TensorRT engine
├── scripts/        导出与自检脚本
└── src/            ROS 2 包
```

## 文档

- `docs/index.md`: 阅读路径与文档约定.
- `docs/design.md`: 研究定位, 架构与设计依据.
- `docs/M1/reproduction.md`: M1 材料准备, 首次部署与构建命令, 含覆写型操作.
- `docs/M1/revalidation.md`: M1 重复验证, 前置恢复与验证命令.
- `docs/M2/reproduction.md`: M2 上位机与传感器硬件外部接口计划与复现步骤.
- `docs/M2/experiments.md`: M2 实测结果与日志索引.
- `docs/M3/reproduction.md`: M3 语义检测节点接口, 构建与实验计划.
- `docs/M3/experiments.md`: M3 检测节点实测结果与日志索引.
- `docs/M1/experiments.md`: M1 实测数值与日志索引.
- `docs/troubleshooting.md`: 故障与诊断.
- `docs/references.md`: 硬件参考资料.

## 最短自检

按 `docs/M1/reproduction.md` 完成首次部署后, 按 `docs/M1/revalidation.md` 执行验证项确认镜像与 TensorRT 可用. 完整步骤见两个文档.

## 许可证

本项目采用 Apache License 2.0, 全文见 `LICENSE`.
