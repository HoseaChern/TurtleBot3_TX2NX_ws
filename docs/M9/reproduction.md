# M9 实机全流程巡检复现

目标: 在实机复现 M6 的完整任务逻辑: 探索建图, 语义冻结, 全局巡检规划, 巡检执行与动态局部避障.

## M9.1 步骤与产物

| 步骤 | 内容 | 产物或状态 | 依赖 |
| --- | --- | --- | --- |
| M9.2 | 前置条件与接口 | M8 冻结产物, M6 配置与场景文件就绪 | M8 通过 |
| M9.3 | 实机全局巡检规划 | 实机 `inspection_route.json` | M9.2 |
| M9.4 | 实机静态巡检执行 | 巡检结果与目标确认日志 | M9.3 |
| M9.5 | 人员动态障碍场景 | 三场景零碰撞, 无死锁日志 | M9.4 |
| M9.6 | 单入口全流程与一致性验收 | `mission_log.jsonl`, 仿真实机对照记录 | M9.5 |

## M9.2 前置条件与接口

1. M8 已通过; 实机冻结地图, 位姿图与 `semantic_map.json` 可用.
2. 实机接口与 M4 契约一致; 任务状态机, 巡检规划器, Nav2 与多层代价地图配置与 M6 相同.
3. 动态障碍场景使用 M6 的穿越, 对向, 临时停留定义与最大通过时间规则; 人员只作为动态障碍进入.

接口与 M6 相同: `/map`, `semantic_map.json`, `inspection_route.json`, `mission_log.jsonl`, `/scan`, `/perception/obstacle_points`, `/cmd_vel`, `/odom`, `/tf`.

素材:

- M8 实机冻结地图, 位姿图, `semantic_map.json` 与 M7 模型.
- M6 同结构的任务状态机, 代价地图, Collision Monitor 与场景文件.
- 实机测试场地, 人员动态障碍, 安全边界, rosbag2 与日志工具.

## M9.3 全局巡检规划与执行

1. 读取 M8 冻结产物, 按 `../design.md` 第 4.3 节巡检优先级生成实机 `inspection_route.json`; 不可达对象记录原因.
2. 已知地图静态执行: 每个目标取得至少 3 次同类别 YOLO 检测与有效深度后确认完成.
3. 局部绕行不修改全局路线目标顺序; 同一目标连续重试失败后记录原因并跳过.
4. 按 M6 场景加入人员动态障碍; `nav2_collision_monitor` 与局部代价地图参与执行.

## 执行命令与日志

在 NX 的 ROS 2 Jazzy 实机容器内执行, 仓库根挂载为 `/workspace`.

```bash
cd /workspace
mkdir -p experiments/run
export M9_LOG_DIR=experiments/run
export M9_DATE=$(date +%F)
set -o pipefail
python3 scripts/mission/plan_inspection.py --map-dir sim/maps/real_field_real --semantic-map sim/maps/real_field_real/semantic_map.json --output sim/routes/m9_inspection_route.json 2>&1 | tee "$M9_LOG_DIR/$M9_DATE-m9-plan.log"
bash real/scripts/run_inspection.sh --map-dir sim/maps/real_field_real --route sim/routes/m9_inspection_route.json --scenario static --output-dir sim/runs/m9_static 2>&1 | tee "$M9_LOG_DIR/$M9_DATE-m9-static.log"
python3 scripts/mission/run_dynamic_scenarios.py --platform real --route sim/routes/m9_inspection_route.json --scenarios sim/scenarios --repeats 3 --output-dir sim/runs/m9_dynamic 2>&1 | tee "$M9_LOG_DIR/$M9_DATE-m9-dynamic.log"
bash real/scripts/run_mission.sh --dynamic --output-dir sim/runs/m9_full 2>&1 | tee "$M9_LOG_DIR/$M9_DATE-m9-full.log"
python3 scripts/mission/check_mission.py --run-dir sim/runs/m9_full --route sim/routes/m9_inspection_route.json --compare-sim sim/runs/m6_full 2>&1 | tee "$M9_LOG_DIR/$M9_DATE-m9-check.log"
```

日志中应出现:

```text
route targets=<数量> inspectable=<数量> unreachable=<数量>
static_inspection: completed=<数量>/<数量> confirmations>=3
dynamic: scenario=crossing success=3/3 collisions=0 deadlock=0
dynamic: scenario=head_on success=3/3 collisions=0 deadlock=0
dynamic: scenario=stop_and_go success=3/3 collisions=0 deadlock=0
mission: state=COMPLETE route_order_preserved=true
sim_real_consistency: state_sequence=match schema=match
truth_inputs: none
timing_regression_p99_percent=<值> (<=10)
```

任何动态场景出现碰撞或死锁时停止复跑并保存现场日志; 场景通过时间不得超过场景文件中规定的上限.

全部验收通过后在 PC 仓库根归档:

```bash
cd ~/Documents/TurtleBot3_TX2NX_ws
mkdir -p experiments/logs/M9
rsync -avz -e ssh --include '*-m9-*.log' --exclude '*' 'changli@192.168.60.2:~/TurtleBot3_TX2NX_ws/experiments/run/' experiments/run/
cp experiments/run/*-m9-*.log experiments/logs/M9/
```

## M9.4 验收

1. 单入口全流程自动完成; 全部可巡检对象覆盖; 每个目标确认次数达标.
2. 动态三场景各连续 3 次: 零碰撞, 无死锁, 通过时间不超过场景上限; 场景定义与上限同 M6.
3. 仿真与实机任务状态序列, 日志字段与产物结构一致.
4. 任务栈无仿真真值输入; 动态障碍未写入全局地图, 全局巡检目标顺序未改变.
5. 下位机实时性 p99 相对 M7 基线退化不超过 10%.

## M9.5 约束与依赖

- 实机与仿真使用相同代码和参数结构; 只替换硬件接口驱动.
- M9 只做集成与实机验收, 不在本阶段新增算法.
- M8 通过, 且 M4 至 M8 全部验收通过.
