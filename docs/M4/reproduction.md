# M4 仿真基础复现

## 目标

在 Gazebo Harmonic 中建立与实机几何一致的 TurtleBot3, 传感器接口, 固定路线 SLAM 建图, 重定位与已知地图静态导航, 为 M5 与 M6 提供统一仿真接口.

前置: M1 至 M3 已完成. 约束见 `../design.md` 第 2 节, 阶段目标见第 5.2 节.

## 步骤

1. 建立 PC 仿真环境并记录版本
   - 安装 ROS 2 Jazzy 对应的 Gazebo Harmonic, `ros_gz`, `turtlebot3_gazebo`, `nav2_bringup`, `slam_toolbox`, RViz2 与 rosbag2.
   - 将发行版, 软件包版本, TurtleBot3 型号写入 `experiments/run/` 的构建日志, 作为后续仿真复现基线.
   - 确认 TurtleBot3 型号与实机一致, 使用 `TURTLEBOT3_MODEL` 固定型号.

2. 测量实机场地并建立同尺度世界
   - 测量墙体外廓, 房间与走廊, 门位置, 家具与目标对象位置.
   - 写入 `sim/worlds/real_field.sdf`; 墙, 门, 地面与固定家具使用与实机一致的尺寸.
   - 工作空间进入世界文件不得依赖绝对路径; 使用 `model://` 或相对 URI.

3. 获取并校验仿真资源
   - 将 Gazebo Fuel 模型下载到 `sim/assets/fuel`, Poly Haven 与 ambientCG 的 PBR 贴图与光照资源下载到 `sim/assets/polyhaven` 与 `sim/assets/ambientcg`.
   - 按下表记录来源, 版本, 许可证与 SHA-256 到 `sim/assets_manifest.yaml`; 运行 `sim/scripts/fetch_sim_assets.py` 校验本地文件.
   - 设置 `GZ_SIM_RESOURCE_PATH` 指向三个资源目录与 `sim/models`.
   - 运行 `gz sim` 时断开网络, 检查日志不得出现缺失模型, 贴图或 PBR 材质告警.

4. 冻结机器人模型与接口契约
   - 冻结 footprint, 机器人半径, 最大线速度与角速度, 相机与激光雷达安装位姿.
   - 写入 `sim/config/robot_contract.yaml`, 至少包含话题名, 消息类型, 坐标系, 发布频率, QoS.
   - 仿真世界发布 `/scan`, `/odom`, `/tf`, `/camera/camera/color/image_raw`, `/camera/camera/aligned_depth_to_color/image_raw`, `/camera/camera/color/camera_info`, `/cmd_vel`, `/perception/obstacle_points`.
   - 将 D435 与 RPLIDAR 的实机参数写入同一契约; 仿真与实机使用同一字段结构.

5. 建立共享深度过滤节点
   - 节点输入对齐深度图像与 `camera_info`, 输出 `/perception/obstacle_points`.
   - 处理链固定为: 去地面, 高度裁剪, 距离裁剪, 降采样.
   - 节点代码由仿真与实机共用; 仿真使用 Gazebo 对齐深度, 实机使用 D435 `align_depth` 输出.
   - 记录输入输出频率, 点云点数和处理耗时; 默认参数写入 `sim/config/depth_filter.yaml`.

6. 配置静态导航与代价地图
   - 全局代价地图: `static_layer` 与 `inflation_layer`.
   - 局部代价地图: 冻结 `static_layer`, `obstacle_layer`, `voxel_layer`, `inflation_layer` 与时间持久层的插件结构与参数文件; M4 只验证静态图层, 动态层在 M6 启用.
   - 配置 Nav2 全局规划器, 控制器, footprint 与目标点容差; 仿真与实机后续共用同一参数结构.

7. 固定路线建图与重定位
   - 用遥控或固定路线驱动机器人, 运行 `slam_toolbox` 在线建图.
   - 保存地图与序列化位姿图到 `sim/maps/real_field/`.
   - 停止建图, 加载序列化位姿图切换到 localization 模式; 确认 `map -> odom` 与机器人位姿稳定.
   - 本步骤不进行前沿探索, 不启用语义节点.

8. 已知地图静态导航验证
   - 在重定位后的地图上指定 3 个已知目标点, 覆盖直行, 转弯与接近障碍.
   - 记录每个目标点的到达状态, 路径长度, 时间与碰撞计数.
   - 验证机器人不订阅 Gazebo 真值话题; 定位只来自 `/scan`, `/odom`, `/tf`.

9. 记录与归档
   - 构建, 启动, 建图, 重定位与导航日志先写入 `experiments/run/`; 通过后人工复制一份代表日志到 `experiments/logs/M4/`.
   - 日志至少包含接口检查, 离线资源加载, 建图, 重定位与 3 个目标点导航.

## 素材

| 类别 | 素材 | 规格或数量 | 存放 |
| --- | --- | --- | --- |
| PC 环境 | Ubuntu 24.04, ROS 2 Jazzy, Gazebo Harmonic, ros_gz, turtlebot3_gazebo, nav2_bringup, slam_toolbox, RViz2, rosbag2 | 1 套 | PC 系统 |
| 机器人模型 | TurtleBot3 底盘, 传感器支架, D435 与 RPLIDAR 仿真模型 | 1 套 | `sim/models` |
| 场地资料 | 实机测试场地尺寸, 墙体, 门, 家具与目标对象位置记录 | 1 份 | `sim/worlds` 与设计记录 |
| 材质与模型 | Gazebo Fuel 模型; Poly Haven 与 ambientCG 的 CC0 材质, 贴图与光照 | 按世界清单 | `sim/assets`, 备份 `/media/ssd_backup/turtlebot3_sim_assets/` |
| 资产清单 | URL, 版本, 许可证, SHA-256, 本地路径 | 1 份 | `sim/assets_manifest.yaml` |
| 接口文件 | `robot_contract.yaml`, 深度过滤参数, Nav2 与代价地图配置 | 各 1 份 | `sim/config` |
| 验收工具 | 接口检查脚本, rosbag2, 无界面 `gz sim` 配置 | 1 套 | `sim/scripts` |

### 素材来源与导入规则

| 来源 | 内容 | 导入方式 |
| --- | --- | --- |
| Gazebo Fuel | 家具, 门, 书架, 消防栓等模型 | `gz fuel download` 后放入 `sim/assets/fuel`; 逐个记录许可证 |
| Poly Haven | HDRI 与 PBR 贴图 | CC0 资产; PBR 贴图按通道导入, HDRI 转为 Gazebo 支持的 cubemap 或作为环境光照输入 |
| ambientCG | PBR 材质 | CC0; albedo, normal, roughness, metalness 贴图按 Gazebo SDF PBR 标签导入 |
| 自建模型 | 机器人, 支架, 目标对象 | 入库 `sim/models`; 记录尺寸来源与许可证 |

1. Gazebo Harmonic 不接受 Gazebo Classic `.material` 脚本; 材质使用 `<material><pbr><metal>` 及贴图标签.
2. 天空 cubemap 使用 `<scene><sky><cubemap_uri>`, 文件类型为 `.dds`; 不支持时使用显式灯光配置并记录.
3. 贴图运行时版本控制在 1K 或 2K; 原始下载文件保留在备份目录.
4. 许可证不明或无法离线加载的资产不得进入世界文件.

## 产物

- `sim/worlds/real_field.sdf`
- `sim/models/`
- `sim/assets_manifest.yaml`
- `sim/scripts/fetch_sim_assets.py`
- `sim/scripts/check_contract.py`
- `sim/config/robot_contract.yaml`
- `sim/config/depth_filter.yaml`
- `sim/config/nav2_params.yaml`
- `sim/config/costmap_params.yaml`
- `sim/maps/real_field/` 地图与位姿图
- `experiments/logs/M4/` 归档日志

## 执行命令与日志

在 PC 仓库根执行. 命令入口与日志名在 M4 实现时固定, 输出先写入 `experiments/run/`, 通过后按阶段归档到 `experiments/logs/M4/`.

```bash
cd ~/Documents/TurtleBot3_TX2NX_ws
mkdir -p experiments/run
export M4_LOG_DIR=experiments/run
export M4_DATE=$(date +%F)
export GZ_SIM_RESOURCE_PATH="$PWD/sim/assets/fuel:$PWD/sim/assets/polyhaven:$PWD/sim/assets/ambientcg:$PWD/sim/models"
export TURTLEBOT3_MODEL=burger
```

环境与软件包:

```bash
set -o pipefail
{ source /opt/ros/jazzy/setup.bash; gz sim --versions; ros2 pkg prefix ros_gz_sim; ros2 pkg prefix turtlebot3_gazebo; ros2 pkg prefix nav2_bringup; ros2 pkg prefix slam_toolbox; } 2>&1 | tee "$M4_LOG_DIR/$M4_DATE-m4-pc-env.log"
```

素材校验与离线启动:

```bash
set -o pipefail
python3 sim/scripts/fetch_sim_assets.py --manifest sim/assets_manifest.yaml --dest sim/assets 2>&1 | tee "$M4_LOG_DIR/$M4_DATE-m4-assets.log"
timeout 60s ros2 launch sim/launch/sim_bringup.launch.py world:=real_field 2>&1 | tee "$M4_LOG_DIR/$M4_DATE-m4-sim-bringup.log"
python3 sim/scripts/check_contract.py --contract sim/config/robot_contract.yaml --forbid-prefix /gazebo 2>&1 | tee "$M4_LOG_DIR/$M4_DATE-m4-contract.log"
```

固定路线建图, 保存, 重定位与导航:

```bash
set -o pipefail
bash sim/scripts/run_mapping.sh --world real_field --route sim/config/m4_fixed_route.yaml --output-dir sim/maps/real_field 2>&1 | tee "$M4_LOG_DIR/$M4_DATE-m4-mapping.log"
bash sim/scripts/run_nav_check.sh --map-dir sim/maps/real_field --goals sim/config/m4_goals.yaml 2>&1 | tee "$M4_LOG_DIR/$M4_DATE-m4-nav.log"
```

日志中应出现:

```text
assets verified: <数量>
PASS topic=/scan type=sensor_msgs/msg/LaserScan
FORBIDDEN_TRUTH_TOPICS: none
map saved: sim/maps/real_field/map.yaml
posegraph saved: sim/maps/real_field/map.posegraph
localization ready: map->odom available
goals_reached=3/3 collision_count=0
```

日志中不得出现 `missing model`, `missing texture`, `PBR` 资源缺失或订阅 `/gazebo/*` 的记录. 上述脚本与 launch 文件是实现 M4 的首批产物; 文件未实现时命令返回非零, 不得记录为通过.

全部验收通过后归档:

```bash
mkdir -p experiments/logs/M4
cp experiments/run/"$M4_DATE"-m4-*.log experiments/logs/M4/
```

## 验收

1. 断网启动 `real_field.sdf`, 日志无缺失模型, 贴图或 PBR 材质告警.
2. `check_contract.py` 检查全部接口话题名, 类型, 坐标系, 频率与 QoS, 结果全部通过.
3. 任务栈节点不订阅 `/gazebo/*` 真值话题; 机器人定位只来自 `/scan`, `/odom`, `/tf`.
4. 遥控底盘可运动; `/scan`, 彩色图像, 对齐深度图像与 `/perception/obstacle_points` 均有输出.
5. 固定路线建图后地图覆盖全部可达区域; 保存地图与位姿图, 并能在 localization 模式重定位.
6. Nav2 在已知地图上依次到达 3 个目标点, 无人工干预, 无碰撞.
7. 接口, 建图, 重定位与导航日志归档到 `experiments/logs/M4/`, 并在 `experiments.md` 记录实测值与偏差.

## 注意

- M4 只验证静态导航. 时间持久层, 动态障碍层与碰撞监控在 M6 启用.
- 实机场地在 M7 测量后若与当前世界不一致, 先更新仿真世界并重新通过 M4 至 M6, 再继续实机.
