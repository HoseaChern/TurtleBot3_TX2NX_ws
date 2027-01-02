# M3 语义检测节点实验记录

构建步骤与实验命令见同目录 `reproduction.md`, 判据见 `../design.md` 第 4.3 节与 4.4 节, D435 图像话题依据见 `../references.md` [H6]. D435 与检测节点联合实验中节点启动, 检测话题, 字段解析, 检测频率与标注图像全部通过. 日志归档目录为 PC 侧 `experiments/logs/M3/`.

## 1. M3 日志索引

| 类别 | 实验项 | 执行端 | 日志文件名 |
| --- | --- | --- | --- |
| 构建 | NX 容器编译 semantic_detector | NX 容器 | `2026-12-30-m3-nx-detector-build.log` |
| 数据流 | D435 与 semantic_detector 联合实验 | NX 容器 | `2026-12-30-m3-nx-detector-stream.log` |
| 可视化 | 标注检测图像采集 | NX 容器 | `2026-12-30-m3-nx-annotated.png` |

## 2. 构建结果

| 项 | 判据 | 实测 | 状态 | 日志 |
| --- | --- | --- | --- | --- |
| 节点编译 | 退出码 0, `semantic_detector` 编译通过 | `Finished <<< semantic_detector [41.9s]`, `1 package finished [42.4s]`; 镜像复用 M2 构建结果 `2026-12-30-m2-nx-image-build.log` | 通过 | `2026-12-30-m3-nx-detector-build.log` |

## 3. 检测节点实验结果

| 项 | 判据 | 实测 | 状态 | 日志 |
| --- | --- | --- | --- | --- |
| 节点启动 | engine 加载成功, 无 TensorRT 初始化错误 | `Engine loaded: images=1x3x640x640 output0=1x84x8400`; `YOLO TensorRT node started` | 通过 | `2026-12-30-m3-nx-detector-stream.log` |
| 检测话题 | `/semantic_detector/detections` 存在, 类型为 `vision_msgs/msg/Detection2DArray` | `ros2 topic echo /semantic_detector/detections --once` 收到消息, `ros2 topic hz` 持续统计; 启动初期 `ros2 topic list` 未列出该话题并出现发现警告 | 通过 | `2026-12-30-m3-nx-detector-stream.log` |
| 字段可解析 | 消息包含类别编号与置信度分数 | `ros2 topic echo` 收到 4 条检测, `class_id='73'` (book), `score=0.3311` 至 `0.3701`; 标注采集帧收到 5 条检测, `score=0.2766` 至 `0.3774` | 通过 | `2026-12-30-m3-nx-detector-stream.log` |
| 检测频率 | `ros2 topic hz` 平均频率不低于 5 Hz | 约 13.38 至 13.95 Hz (window 15 至 175) | 通过 | `2026-12-30-m3-nx-detector-stream.log` |
| 标注图像 | 输出带检测框与类别/置信度标签的 PNG | 640x480 RGB PNG, 509648 字节; 5 个绿色检测框, 标签为 `#73` 与置信度 `0.28` 至 `0.38`, 框位置与书架上的书籍区域对应 | 通过 | `2026-12-30-m3-nx-annotated.png` |

## 4. 偏差与实现边界

1. 镜像复用 M2 已构建的 `jazzy_minimal:arm64`, 未单独执行 M3 镜像构建; 依赖与构建日志见 `experiments/logs/M2/2026-12-30-m2-nx-image-build.log`.
2. 标注图像采集帧检出 5 个类别 `73` (book) 目标, 置信度 `0.2766` 至 `0.3774`; `ros2 topic echo --once` 采样帧早于标注采集帧, 检出 4 个目标. 两次采样对应不同帧, 数量差异不作为偏差.
3. 检测节点启动日志出现 TensorRT `Using an engine plan file across different models of devices` 警告, engine 加载成功且节点正常运行. 原因与处置见 `../troubleshooting.md` 第 7 节.
4. D435 启动日志报告设备以 USB 2.1 端口连接且性能降低, 同时出现 `rgb_camera.power_line_frequency` 超出范围的参数告警; 相机话题约 12.9 Hz, 检测节点仍通过全部判据. 原因见 `../troubleshooting.md` 第 6 节.
5. `capture_m3_visual.py` 分别缓存最近一帧标注图与最近一条检测消息, 不校验两条消息的 `header.stamp` 是否一致; 本表所列数量, 标签与 PNG 来自同一次采集运行的输出, 但脚本本身不保证二者属于同一帧.
6. 当前节点使用 class-agnostic NMS 与硬编码的模型形状, 输出类别编号而不输出类别名称; 这些是 `../design.md` 第 4.3.4 节列出的当前实现边界, 不在 M3 验收判据内.
