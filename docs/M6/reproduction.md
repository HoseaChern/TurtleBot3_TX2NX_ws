# M6 仿真全流程巡检复现

目标: 读取 M5 冻结地图与语义地图, 规划优先级驱动的全局巡检路线, 在已知地图上执行静态巡检, 启用多层局部代价地图与动态避障, 完成单入口全流程任务. 设计依据见 `../design.md` 第 4.3 至 4.5 节, 导航与代价地图资料见 `../references.md` [S6].

## M6.1 步骤与产物

| 步骤 | 内容 | 产物或状态 | 依赖 |
| --- | --- | --- | --- |
| M6.2 | 前置条件与接口 | M5 冻结产物, 共享深度过滤节点, 动态场景配置 | M5 通过 |
| M6.3 | 全局巡检规划 | `inspection_route.json` | M6.2 |
| M6.4 | 已知地图静态巡检执行 | 巡检结果与每个目标的多次确认 | M6.3 |
| M6.5 | 多层代价地图与动态避障 | 局部队列图层与 `nav2_collision_monitor`; 三场景日志 | M6.4 |
| M6.6 | 单入口全流程与一致性验收 | `mission_log.jsonl` 与地图, 语义, 路线, 结果 | M6.5 |

## M6.2 前置条件与接口

前置条件:

1. M5 已通过; 冻结地图, 位姿图, `semantic_map.json` 与 YOLO 仍可用.
2. M4 的共享深度过滤节点输出 `/perception/obstacle_points`.
3. Nav2 全局与局部代价地图, `nav2_collision_monitor`, 动态 actor 与场景文件已配置.

接口:

| 接口 | 类型或路径 | 说明 |
| --- | --- | --- |
| 冻结地图 | `/map` 与保存文件 | 全局规划输入 |
| 语义地图 | `semantic_map.json` | 只读 `confirmed` 对象; `candidate` 不进入必检集合 |
| 巡检路线 | `inspection_route.json` | 目标 ID 顺序, 视点位姿, 目标函数值, 不可达原因 |
| 任务日志 | `mission_log.jsonl` | 时间, 状态, 事件, 目标 ID, 结果, 原因 |
| 动态场景 | `sim/scenarios/*.yaml` | 障碍轨迹, 速度, 起始时刻, 最大通过时间 |

素材:

- M5 冻结地图, 位姿图, `semantic_map.json` 与 ONNX 模型.
- `/scan`, 对齐深度, `camera_info`, `/perception/obstacle_points` 与 Nav2 参数.
- `nav2_collision_monitor` 安全多边形参数.
- 动态 actor 模型, 轨迹, 速度与三个场景文件; rosbag2 与任务日志工具.

## M6.3 全局巡检规划

1. 对每个可巡检 `confirmed` 对象生成视点: 位于空闲栅格, 满足 footprint 与安全裕量, 到对象有地图视线; 不可达对象记录原因并排除.
2. 按 `../design.md` 第 4.3 节巡检优先级 $P_o^{ins}$ 与目标函数 $\min(\sum_k P_{o_k}^{ins} t_k + \mu L)$ 求解开环巡回路序.
3. 路线输出后先做离线合法性检查, 再进入执行; 建图完成前不运行规划器.

## M6.4 巡检执行与确认

1. 任务管理器按路线发送视点到 Nav2; 到达视点不等于完成.
2. 每个目标须位于相机视场与有效深度范围内, 取得至少 3 次同类别 YOLO 检测与有效深度后才记录完成.
3. 同一目标连续重试失败时记录原因并跳过, 继续后续目标.
4. 局部绕行不修改 `inspection_route.json` 的全局目标顺序.

## M6.5 多层代价地图与动态避障

1. 全局代价地图: `static_layer` 与 `inflation_layer`; 不写入动态障碍.
2. 局部代价地图: `static_layer`, `obstacle_layer` (`/scan`), `voxel_layer` (`/perception/obstacle_points`), `inflation_layer` 与时间持久层.
3. `nav2_collision_monitor` 使用 `/scan` 与安全多边形执行减速或停止.
4. 动态场景: 穿越, 对向, 临时停留. 场景文件固定障碍轨迹, 速度, 起始时刻与最大通过时间; 最大通过时间取无障碍基线通过时间的 1.5 倍 (经验选择, 由同场景无障碍基线实测确认).
5. 动态障碍只进入局部代价地图; 不改变全局路线目标顺序.

## 执行命令与日志

在 PC 仓库根执行; 先完成 M5 并保持冻结产物不变.

```bash
cd ~/Documents/TurtleBot3_TX2NX_ws
mkdir -p experiments/run
export M6_LOG_DIR=experiments/run
export M6_DATE=$(date +%F)
set -o pipefail
python3 scripts/mission/plan_inspection.py --map-dir sim/maps/real_field --semantic-map sim/maps/real_field/semantic_map.json --output sim/routes/m6_inspection_route.json 2>&1 | tee "$M6_LOG_DIR/$M6_DATE-m6-plan.log"
bash sim/scripts/run_inspection.sh --map-dir sim/maps/real_field --route sim/routes/m6_inspection_route.json --scenario static --output-dir sim/runs/m6_static 2>&1 | tee "$M6_LOG_DIR/$M6_DATE-m6-static.log"
python3 scripts/mission/run_dynamic_scenarios.py --world real_field --route sim/routes/m6_inspection_route.json --scenarios sim/scenarios --repeats 3 --output-dir sim/runs/m6_dynamic 2>&1 | tee "$M6_LOG_DIR/$M6_DATE-m6-dynamic.log"
bash sim/scripts/run_mission.sh --world real_field --dynamic --output-dir sim/runs/m6_full 2>&1 | tee "$M6_LOG_DIR/$M6_DATE-m6-full.log"
python3 scripts/mission/check_mission.py --run-dir sim/runs/m6_full --route sim/routes/m6_inspection_route.json 2>&1 | tee "$M6_LOG_DIR/$M6_DATE-m6-check.log"
```

日志中应出现:

```text
route targets=<数量> inspectable=<数量> unreachable=<数量>
static_inspection: completed=<数量>/<数量> confirmations>=3
dynamic: scenario=crossing success=3/3 collisions=0 deadlock=0
dynamic: scenario=head_on success=3/3 collisions=0 deadlock=0
dynamic: scenario=stop_and_go success=3/3 collisions=0 deadlock=0
mission: state=COMPLETE route_order_preserved=true
truth_inputs: none
```

动态场景每次通过时间不得超过场景文件中的上限; 上限取无障碍基线通过时间的 1.5 倍. 任何 collision 或死锁非零时停止后续复跑.

全部验收通过后归档:

```bash
mkdir -p experiments/logs/M6
cp experiments/run/"$M6_DATE"-m6-*.log experiments/logs/M6/
```

## M6.6 验收

1. 全局路线覆盖全部可巡检 `confirmed` 对象; 不可达对象有原因; 路线顺序满足巡检优先级目标.
2. 静态巡检按路线完成全部目标, 每个目标取得至少 3 次有效 YOLO 确认与有效深度.
3. 动态三场景各连续 3 次: 碰撞次数为 0, 无死锁, 通过时间不超过场景上限.
4. 单入口 `EXPLORE -> FINALIZE_MAP -> RELOCALIZE -> PLAN_TOUR -> INSPECT -> COMPLETE` 自动完成.
5. 任务栈日志无 Gazebo 真值输入; 动态障碍未写入全局地图, 路线目标顺序未改变.

## M6.7 依赖

M5 通过. M6 全部通过后才能执行 M7.
