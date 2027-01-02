# M5 仿真探索与语义复现

目标: 用项目类别 YOLOv8n 从仿真 RGB 图像检测语义对象, 在自主探索过程中建立带优先级的语义地图, 探索结束后冻结地图与语义地图. 模型与优先级依据见 `../design.md` 第 4.2 与 4.3 节与 `../references.md` [2], [5], [S9].

## M5.1 步骤与产物

| 步骤 | 内容 | 产物或状态 | 依赖 |
| --- | --- | --- | --- |
| M5.2 | 前置条件, 接口与数据契约 | M4 世界, 地图, 深度与 TF 输入就绪 | M4 通过 |
| M5.3 | 项目类别数据集与 YOLOv8n 微调 | 数据集卡, 标注文件, 自建类别 ONNX 与哈希 | M5.2 |
| M5.4 | 语义建图与对象状态 | `semantic_map.json`, `candidate` 与 `confirmed` 对象 | M5.3 |
| M5.5 | 语义优先级探索与冻图 | 冻结地图, 位姿图, 语义地图与探索日志 | M5.4 |
| M5.6 | 验收与归档 | 模型评价, 地图与语义日志写入 `experiments.md` | M5.5 |

## M5.2 前置条件与接口

前置条件:

1. M4 已通过, `robot_contract.yaml`, 仿真世界, 共享深度过滤节点与地图可用.
2. M4 固定路线 bag 包含 RGB 图像, 对齐深度, `camera_info`, TF 与机器人位姿.
3. PC 训练环境包含 Python 3.12, PyTorch cu128, Ultralytics 与标注工具.

接口:

| 接口 | 类型或路径 | 说明 | 依据 |
| --- | --- | --- | --- |
| RGB 图像 | `/camera/camera/color/image_raw` | YOLO 唯一输入图像; 仿真由 Gazebo 相机发布 | M4 契约 |
| 对齐深度 | `/camera/camera/aligned_depth_to_color/image_raw` | 仅用于检测框投影 | M4 契约 |
| 相机参数 | `/camera/camera/color/camera_info` | 内参与畸变参数 | M4 契约 |
| 检测结果 | `/semantic_detector/detections` | `vision_msgs/msg/Detection2DArray`; 类别数由模型元数据读取 | M3 接口 |
| 语义地图 | `sim/maps/<world>/semantic_map.json` | 冻结对象列表与观测统计 | 本阶段约定 |
| 模型资产 | `models/<model>.onnx` | 建模, 训练与导出产物; 记录 SHA-256 | 本阶段约定 |

语义对象字段: `id`, `category`, `position`, `score_max`, `score_mean`, `observations`, `position_covariance`, `first_seen`, `last_seen`, `status`, `priority`.

素材:

- PC 训练环境: Python 3.12, PyTorch cu128, Ultralytics, 标注工具.
- 仿真 RGB 图像数据集与标注; 独立测试场景与对象放置清单.
- 语义地图 schema, 语义可视化配置, rosbag2 与日志工具.
- M4 已加载的 PBR 材质, 光照与目标对象模型.

## M5.3 项目类别与 YOLO 模型

项目类别: `chair`, `door`, `bookshelf`, `fire_hydrant`, `book`. COCO 预训练 YOLOv8n 只包含 `chair`, `book`, `fire_hydrant`; `door` 与 `bookshelf` 必须通过项目数据微调获得.

| 类别 | 标注对象 | 优先级 | 仿真 Recall | 仿真 Precision |
| --- | --- | --- | --- | --- |
| `door` | 单个门扇或门框实例 | 高 | 0.95 | 0.85 |
| `fire_hydrant` | 单个消防栓 | 高 | 0.95 | 0.85 |
| `bookshelf` | 整组书架或柜体 | 中 | 0.85 | 0.85 |
| `chair` | 单把椅子 | 中 | 0.85 | 0.85 |
| `book` | 单本或成组堆叠的书 | 低 | 0.85 | 0.80 |

约束:

1. 仿真数据由加载 PBR 材质后的 Gazebo 相机采集, 覆盖多视角, 距离, 光照与遮挡; 标签只用于离线训练与测试, 不进入推理.
2. 数据集按场景划分训练, 验证, 测试集; 同一场景相邻帧不得跨集合.
3. 预处理与后处理保持 M3 逻辑: letterbox, RGB, 归一化, 类别映射, 置信度阈值, class-aware NMS 与 `max_detections`; 类别数与类别名从模型元数据读取.
4. 仿真与实机使用同一 ONNX, 同一后处理与阈值. 实机阶段由该 ONNX 转换 TensorRT 8.2 engine.

## M5.4 语义建图与优先级

1. 检测框中心对应的深度取有效邻域中值, 由相机内参反投影到相机坐标系, 再由 TF 变换到 `map`.
2. 观测按类别与质心距离关联; 关联距离按类别配置. 同一对象至少 3 次有效观测且来自至少 2 个视角后才转为 `confirmed`; 其余保持 `candidate`.
3. 前沿效用使用 `../design.md` 第 4.3 节的 $U(f)$: 未确认或证据不足对象附近的前沿获得语义加成; 证据饱和后加成下降.
4. 探索完成条件: 没有可达前沿. 完成后保存地图, 位姿图与 `semantic_map.json`, 冻结语义地图.

## 执行命令与日志

在 PC 仓库根执行. 先用 M4 仿真世界生成项目类别数据集, 再微调与导出. 训练命令在 PC 的 UV 训练环境执行.

```bash
cd ~/Documents/TurtleBot3_TX2NX_ws
mkdir -p experiments/run
export M5_LOG_DIR=experiments/run
export M5_DATE=$(date +%F)
set -o pipefail
python3 sim/scripts/build_semantic_dataset.py --world real_field --output sim/datasets/semantic_v1 --seed 0 2>&1 | tee "$M5_LOG_DIR/$M5_DATE-m5-dataset.log"
yolo detect train data=sim/datasets/semantic_v1/data.yaml model=yolov8n.pt imgsz=640 epochs=100 project=sim/runs name=m5_yolov8n seed=0 2>&1 | tee "$M5_LOG_DIR/$M5_DATE-m5-train.log"
yolo export model=sim/runs/m5_yolov8n/weights/best.pt format=onnx opset=12 imgsz=640 2>&1 | tee "$M5_LOG_DIR/$M5_DATE-m5-export.log"
python3 scripts/semantic/evaluate_yolo.py --model sim/runs/m5_yolov8n/weights/best.onnx --data sim/datasets/semantic_v1/data.yaml --split test 2>&1 | tee "$M5_LOG_DIR/$M5_DATE-m5-eval.log"
bash sim/scripts/run_explore_semantic.sh --world real_field --model sim/runs/m5_yolov8n/weights/best.onnx --output-dir sim/maps/real_field 2>&1 | tee "$M5_LOG_DIR/$M5_DATE-m5-explore.log"
python3 scripts/semantic/check_semantic_map.py --semantic-map sim/maps/real_field/semantic_map.json --min-observations 3 2>&1 | tee "$M5_LOG_DIR/$M5_DATE-m5-semantic-check.log"
```

日志中应出现:

```text
dataset: classes=5 images=<数量> seed=0
epochs=100; best.pt exists
export: ONNX opset=12 imgsz=640
mAP50=<值>; per-class recall/precision 达到 M5.3 门限
frontier: semantic_bonus_applied=<次数>
exploration_complete: reachable_frontiers=0
semantic_map_frozen: confirmed=<数量> candidate=<数量>
```

日志中不得出现 Gazebo 对象标签或世界坐标进入检测与语义节点的记录. 数据集, 训练, 导出与验收脚本尚未实现时命令返回非零, 不得宣称通过.

全部验收通过后归档:

```bash
mkdir -p experiments/logs/M5
cp experiments/run/"$M5_DATE"-m5-*.log experiments/logs/M5/
```

## M5.5 验收

1. 独立仿真测试集每类达到 M5.3 表门限; 每类 mAP50 不低于 0.80. 逐类门限为经验选择, 由独立仿真测试集验证; 不达标时补充数据或微调, 不以降低门限替代.
2. 语义地图位置误差中位数不大于 0.3 m, 90 分位不大于 0.5 m; 指定目标对象召回率不低于 0.9.
3. 低置信度对象保持 `candidate`, 经多视角确认后成为 `confirmed`; 候选对象不进入巡检目标.
4. 语义优先级实际改变前沿排序; 已确认且证据饱和的对象不再被反复优先观察.
5. 自动探索至无可达前沿, 可达自由区域覆盖率不低于 95%; 地图与语义地图冻结.
6. 任务栈日志中不存在 Gazebo 对象标签, 世界坐标或真值位姿输入.

## M5.6 依赖

M4 通过. M5 通过后才能执行 M6.
