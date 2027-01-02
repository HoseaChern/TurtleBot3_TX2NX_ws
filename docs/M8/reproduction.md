# M8 实机探索与语义复现

目标: 用 M7 联合微调模型在实机复现 M5 的自主探索与语义建图逻辑.

## M8.1 步骤与产物

| 步骤 | 内容 | 产物或状态 | 依赖 |
| --- | --- | --- | --- |
| M8.2 | 前置条件与接口 | 实机环境, 联合微调模型, 实机测试集就绪 | M7 通过 |
| M8.3 | 实机前沿探索与语义建图 | 冻结地图, 位姿图与 `semantic_map.json` | M8.2 |
| M8.4 | 实机模型与语义评价 | 逐类 YOLO 指标, 位置误差, 日志 | M8.3 |
| M8.5 | 验收与归档 | 实机探索与语义日志写入 `experiments.md` | M8.4 |

## M8.2 前置条件与接口

1. M7 已通过; 联合微调 ONNX 已重新通过 M5 与 M6 仿真验收.
2. 实机接口与 M4 契约一致; 共享深度过滤节点, SLAM, 前沿探索与语义建图节点可用.
3. 检测输入只有 D435 RGB 图像; 深度与 TF 只用于投影.

接口与 M5 相同: `/camera/camera/color/image_raw`, `/camera/camera/aligned_depth_to_color/image_raw`, `/camera/camera/color/camera_info`, `/semantic_detector/detections`, `/map`, `semantic_map.json`.

素材:

- M7 实机环境, 联合微调 ONNX, 模型哈希与独立实机测试集.
- M5 的探索, 语义, 检测后处理与优先级配置.
- 实机语义地图与日志工具, 人工测量记录.

## M8.3 实机探索与语义

1. 使用与 M5 相同的节点与参数结构: SLAM, 前沿探索, 语义建图, 检测后处理与语义优先级.
2. 语义对象按类别与质心距离关联; 至少 3 次有效观测且来自至少 2 个视角后才为 `confirmed`; 其余保持 `candidate`.
3. 语义优先级调整实机前沿排序; 证据饱和后降低语义加成; 低置信度对象经再次观察确认.
4. 探索至无可达前沿后保存并冻结地图, 位姿图与 `semantic_map.json`.

## 执行命令与日志

在 NX 的 ROS 2 Jazzy 实机容器内执行, 仓库根挂载为 `/workspace`. 使用 M7 已通过仿真回归的联合微调模型.

```bash
cd /workspace
mkdir -p experiments/run
export M8_LOG_DIR=experiments/run
export M8_DATE=$(date +%F)
set -o pipefail
bash real/scripts/run_explore_semantic.sh --model models/yolov8n_project.onnx --output-dir sim/maps/real_field_real 2>&1 | tee "$M8_LOG_DIR/$M8_DATE-m8-explore.log"
python3 scripts/semantic/evaluate_yolo.py --model models/yolov8n_project.onnx --data datasets/real_semantic_v1/data.yaml --split real_test 2>&1 | tee "$M8_LOG_DIR/$M8_DATE-m8-eval.log"
python3 scripts/semantic/check_semantic_map.py --semantic-map sim/maps/real_field_real/semantic_map.json --min-observations 3 2>&1 | tee "$M8_LOG_DIR/$M8_DATE-m8-semantic-check.log"
```

日志中应出现:

```text
model_sha256=<值>
exploration_complete: reachable_frontiers=0
semantic_map_frozen: confirmed=<数量> candidate=<数量>
mAP50=<值>; per-class recall/precision 达到 M5.3 门限
position_error_median_m<=0.5; target_recall>=0.9
```

日志中不得出现仿真专用节点, Gazebo 真值或人工目标坐标输入. 模型哈希与仿真不一致, 或逐类指标不达标时停止 M8.

全部验收通过后在 PC 仓库根归档:

```bash
cd ~/Documents/TurtleBot3_TX2NX_ws
mkdir -p experiments/logs/M8
rsync -avz -e ssh --include '*-m8-*.log' --exclude '*' 'changli@192.168.60.2:~/TurtleBot3_TX2NX_ws/experiments/run/' experiments/run/
cp experiments/run/*-m8-*.log experiments/logs/M8/
```

## M8.4 验收

1. 实机独立测试集达到 `../M5/reproduction.md` 的逐类门限; 模型哈希与仿真一致.
2. 实机语义对象位置误差中位数不大于 0.5 m; 指定目标对象召回率不低于 0.9 (经验选择, 由独立实机测试集与人工测量记录核对).
3. 语义优先级在实机探索中生效; 低置信度对象经再次观察确认.
4. 探索结束后冻结地图与语义地图; 任务日志字段与状态结构同 M5.
5. 任务栈日志无 Gazebo 真值或人工目标坐标输入.

## M8.5 约束与依赖

- 语义只来自 D435 RGB 图像与 YOLO 推理; 深度只用于投影.
- M8 只做探索与语义, 不规划巡检路线.
- M7 通过; M8 通过后才能执行 M9.
