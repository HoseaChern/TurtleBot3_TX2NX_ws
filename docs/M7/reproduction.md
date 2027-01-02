# M7 实机基础复现

目标: 在实机复现 M4 的接口与导航逻辑, 标定传感器外参, 建立下位机实时性基线, 采集并标注实机语义数据集. 接口依据见 `../references.md` [H3], [H4], [H5].

## M7.1 步骤与产物

| 步骤 | 内容 | 产物或状态 | 依赖 |
| --- | --- | --- | --- |
| M7.2 | 前置条件, 硬件与接口 | OpenCR, 底盘, D435, RPLIDAR 接入 | M6 通过 |
| M7.3 | 接口检查与外参标定 | `robot_contract.yaml` 实机通过, 标定结果与 TF | M7.2 |
| M7.4 | 实机建图, 重定位与导航 | 实机地图与位姿图, 3 个目标点导航日志 | M7.3 |
| M7.5 | 下位机实时性基线 | 控制周期, `/cmd_vel` 到 `/odom` 延迟与通信记录 | M7.4 |
| M7.6 | 实机数据采集, 标注与联合微调 | 实机数据集, 数据集卡, 联合微调 ONNX | M7.5 |

## M7.2 前置条件与接口

前置条件:

1. M6 已全部通过; M4 的 `robot_contract.yaml`, 共享深度过滤节点与 Nav2 配置可用.
2. 实机测试场地与仿真世界几何一致; 目标对象为椅子, 门, 书架, 消防栓, 书.
3. 实机具备安全运行空间; 动态障碍场景不在本阶段执行.

接口:

| 链路 | 实机来源 | 契约 |
| --- | --- | --- |
| 底盘与里程计 | OpenCR 固件与 TurtleBot3 bringup | `/odom`, `/tf`, `/cmd_vel` |
| 激光扫描 | RPLIDAR 驱动 | `/scan` |
| 彩色与对齐深度 | D435 驱动 | `/camera/camera/color/image_raw`, `/camera/camera/aligned_depth_to_color/image_raw`, `camera_info` |
| 深度障碍点 | 共享深度过滤节点 | `/perception/obstacle_points` |
| 标定 | 相机到 `base_link`, RPLIDAR 到 `base_link` | URDF 与外参配置文件 |

素材:

- TurtleBot3 底盘, OpenCR, 电源, USB 线, D435, RPLIDAR, 安装支架.
- 实机测试场地与目标对象: 椅子, 门, 书架, 消防栓, 书.
- 卷尺, 标定板或标定靶, TF 检查工具.
- 实机 RGB 数据存储, 标注工具, 数据集划分与微调环境.
- M4 的 `robot_contract.yaml`, 深度过滤节点, Nav2 配置.

## M7.3 外参标定与实时性基线

1. 用标定板或标定靶求相机到 `base_link` 外参; 用安装测量与扫描匹配核对 RPLIDAR 到 `base_link` 外参.
2. 保持 `map -> odom` 只由 `slam_toolbox` 发布; 机器人底座到传感器为静态 TF.
3. 记录 `cmd_vel` 到 `odom` 响应延迟, 控制周期与通信丢失情况, 形成 p99 基线; 后续回归退化不超过 10%.
4. 实机固定路线建图并保存; 用 localization 模式重定位; Nav2 到达 3 个已知目标点.

## M7.4 实机数据集与联合微调

1. 用 D435 采集实机 RGB 图像, 按 M5 类别表与标注规范标注; 与仿真数据联合训练.
2. 数据集按场景与视角划分; 每类训练实例不少于 300 个, 独立测试实例不少于 100 个 (经验选择, 由 M7 数据集统计脚本核对); 同一场景相邻帧不得跨集合.
3. 导出联合微调 ONNX 并记录哈希; 该模型先在仿真重跑 M5 与 M6 全部验收, 再进入 M8.

## 执行命令与日志

在 NX 的 ROS 2 Jazzy 实机容器内执行, 仓库根挂载为 `/workspace`, 实机设备挂载为 `/dev`. 以下命令输出先写入 NX 的 `experiments/run/`, 通过后由 PC 复制到 `experiments/logs/M7/`.

```bash
cd /workspace
mkdir -p experiments/run
export M7_LOG_DIR=experiments/run
export M7_DATE=$(date +%F)
set -o pipefail
bash real/scripts/run_contract.sh --contract sim/config/robot_contract.yaml 2>&1 | tee "$M7_LOG_DIR/$M7_DATE-m7-contract.log"
bash real/scripts/run_calibration.sh --output-dir sim/calibration 2>&1 | tee "$M7_LOG_DIR/$M7_DATE-m7-calibration.log"
bash real/scripts/run_mapping_nav.sh --map-dir sim/maps/real_field_real --goals sim/config/m7_goals.yaml 2>&1 | tee "$M7_LOG_DIR/$M7_DATE-m7-mapping-nav.log"
bash real/scripts/measure_timing.sh --duration 300 --output sim/runs/m7_timing.json 2>&1 | tee "$M7_LOG_DIR/$M7_DATE-m7-timing.log"
bash real/scripts/collect_dataset.sh --output datasets/real_semantic_v1 2>&1 | tee "$M7_LOG_DIR/$M7_DATE-m7-dataset.log"
```

在 PC 上完成标注并联合微调后, 输出模型到 `models/yolov8n_project.onnx`; 联合训练日志写入 `experiments/run/`, 并记录模型哈希. 之后重新执行 M5 与 M6 的仿真验收命令, 全部通过后再进入 M8.

日志中应出现:

```text
contract: PASS topics=<数量> forbidden_truth=none
calibration: camera_to_base=<文件> lidar_to_base=<文件>
mapping: map saved; posegraph saved
localization: map->odom ready
nav: goals_reached=3/3
timing: cmd_to_odom_p99_ms=<值> lost=<值>
dataset: train_per_class>=300 test_per_class>=100
sim_regression: M5=pass M6=pass
```

日志中不得出现仿真专用节点或 Gazebo 真值话题. 任何契约, 标定, 导航, 实时性或仿真回归失败时不得进入 M8.

全部验收通过后在 PC 仓库根归档:

```bash
cd ~/Documents/TurtleBot3_TX2NX_ws
mkdir -p experiments/logs/M7
rsync -avz -e ssh --include '*-m7-*.log' --exclude '*' 'changli@192.168.60.2:~/TurtleBot3_TX2NX_ws/experiments/run/' experiments/run/
cp experiments/run/*-m7-*.log experiments/logs/M7/
```

## M7.5 验收

1. 实机接口与 M4 契约一致; 无仿真专用节点.
2. 实机固定路线建图, 重定位与 3 个已知地图目标点导航通过.
3. 下位机控制周期, `/cmd_vel` 到 `/odom` 延迟与通信记录完整; 后续 p99 退化不超过 10%.
4. 实机数据集达到 M7.4 的规模与划分要求.
5. 联合微调后的模型重新通过 M5 与 M6 仿真验收.

## M7.6 依赖

M6 通过. M7 通过后才能执行 M8.
