# 系统设计与实施计划

## 1. 目标与阶段策略

最终目标: 让机器人在未知室内环境中自主完成探索建图, 语义记录, 全局巡检规划, 导航执行与动态避障.

执行策略固定为四步:

1. 在未知环境中自主探索, 建立二维占据栅格地图.
2. 探索过程中由 RGB 摄像机图像经 YOLO 推理识别语义对象, 记录类别, 地图坐标, 置信度与观测证据, 并按语义优先级调整前沿探索顺序.
3. 建图完成后冻结地图与语义地图, 依据语义对象生成巡检视点, 用语义优先级规划全局巡检路线.
4. 沿全局路线执行巡检, 在已知地图导航中使用多层局部代价地图完成动态障碍避让.

开发顺序固定为全部仿真在前, 全部实机在后:

```mermaid
flowchart LR
  BASE["M1-M3 基线"] --> M4["M4 仿真基础"] --> M5["M5 仿真探索与语义"] --> M6["M6 仿真全流程巡检"]
  M6 --> M7["M7 实机基础"] --> M8["M8 实机探索与语义"] --> M9["M9 实机全流程巡检"]
```

M1 至 M3 已完成运行环境, 传感器数据流与单帧 YOLOv8n TensorRT 检测基线. M4 至 M6 交付完整仿真系统; M6 全部通过前不执行 M7 至 M9 实机任务.

## 2. 平台与约束

| 设备 | 角色 | 关键配置 |
| --- | --- | --- |
| PC | 编码, 训练, 仿真 | Ubuntu 24.04 amd64, ROS 2 Jazzy, CUDA 12.9, PyTorch cu128, Ultralytics, Gazebo Harmonic |
| NX | 实机编译与推理 | Jetson TX2 NX, JetPack 4.6.6, Ubuntu 18.04 aarch64, CUDA 10.2, TensorRT 8.2, 4GB 内存, 外接 NVMe |

约束:

1. NX 的 TensorRT 固定为 8.2, CUDA 固定为 10.2; 推理走 TensorRT 原生 C++ 接口.
2. 语义只能来自 RGB 摄像机图像与 YOLO 推理. 深度只用于把检测框投影到地图坐标, 不用于识别类别.
3. 仿真对象标签, 世界坐标与机器人真值位姿只用于离线评分, 不得进入检测, 建图, 语义, 规划或任务节点.
4. 仿真与实机只替换接口驱动. SLAM, 语义建图, 任务状态机, 规划, Nav2 与日志格式使用相同代码和参数结构.
5. 全局巡检规划只读取冻结地图与 `semantic_map.json`; 建图完成前不进入巡检规划.
6. 动态障碍只进入局部代价地图; 全局代价地图保持静态; 局部绕行不改变全局巡检目标顺序.
7. 每个阶段先通过对应仿真验收; 实机阶段发现几何, 传感器或模型差异时, 先更新仿真并重新通过对应仿真验收, 再继续实机.

## 3. 目标架构

```mermaid
flowchart TB
  SIM["PC 仿真端: Gazebo Harmonic TurtleBot3"] --> CONTRACT["robot_contract.yaml 接口"]
  REAL["NX 实机端: OpenCR + D435 + RPLIDAR"] --> CONTRACT
  CONTRACT --> SLAM["SLAM Toolbox: 2D 占据栅格地图"]
  CONTRACT --> YOLO["YOLO 推理节点: Detection2DArray"]
  YOLO --> SEM["Semantic Mapper: semantic_map.json"]
  SLAM --> TASK["Task Manager: EXPLORE -> FINALIZE_MAP -> RELOCALIZE -> PLAN_TOUR -> INSPECT -> COMPLETE"]
  SEM --> TASK
  TASK --> PLAN["Inspection Planner: inspection_route.json"]
  PLAN --> NAV["Nav2: 全局与局部代价地图, Collision Monitor"]
  SLAM --> NAV
  NAV --> CONTRACT
```

层次与职责:

| 层次 | 节点或模块 | 职责 |
| --- | --- | --- |
| 运行环境 | Jazzy 容器, NVIDIA runtime, TensorRT 8.2 | GPU 访问, 推理与 ROS 2 运行 |
| 接口层 | 仿真桥接或实机驱动 | 发布同一组传感器话题, 接收 `/cmd_vel` |
| 建图层 | `slam_toolbox` | 未知环境建图; 保存地图与位姿图; localization 模式重定位 |
| 语义层 | YOLO 检测节点, 语义建图节点 | RGB 检测, 深度投影, 对象关联, 优先级与 `semantic_map.json` |
| 任务层 | 任务管理器, 前沿探索, 巡检规划器 | 状态机, 前沿排序, 全局巡检路线, 巡检执行 |
| 导航层 | Nav2, 多层代价地图, Collision Monitor | 全局路径, 局部避障, 安全减速与停车 |
| 证据层 | 任务日志, rosbag, 地图与路线文件 | 验收与复现凭据 |

## 4. 模型与方法

### 4.1 任务状态与数据流

1. `EXPLORE`: `slam_toolbox` 建图; 前沿探索通过 Nav2 驱动移动; 语义建图节点在线记录 YOLO 检测对象; 前沿排序使用语义优先级.
2. `FINALIZE_MAP`: 没有可达前沿时机器人停止, 保存地图与位姿图, 冻结 `semantic_map.json`.
3. `RELOCALIZE`: 使用保存的位姿图切换 `slam_toolbox` 到 localization 模式, 继续发布 `map -> odom`.
4. `PLAN_TOUR`: 读取冻结地图与语义地图, 生成巡检视点, 计算全局路径代价, 求解巡检路线, 输出 `inspection_route.json`.
5. `INSPECT`: 按路线执行; 到达视点后需在相机视场与深度有效范围内取得多次 YOLO 检测; 局部代价地图与 Collision Monitor 处理动态障碍.
6. `COMPLETE`: 所有目标完成或记录跳过原因, 保存任务日志与结果.

### 4.2 语义检测与语义地图

项目类别: `chair`, `door`, `bookshelf`, `fire_hydrant`, `book`. COCO 预训练 YOLOv8n 只包含 `chair`, `book`, `fire_hydrant`; `door` 与 `bookshelf` 必须由项目类别数据集微调得到.

检测链路:

1. RGB 图像输入 YOLOv8n; 预处理包括 letterbox, RGB, 归一化.
2. 输出解码使用类别最大分数, 置信度阈值, class-aware NMS 与 `max_detections`.
3. 类别数与类别名从模型元数据读取; 仿真与实机使用同一 ONNX, 同一后处理与阈值.

语义地图:

- 检测框中心对应的对齐深度取有效邻域中值, 由相机内参反投影到相机坐标系, 由 TF 变换到 `map`.
- 观测按类别与质心距离关联; 对象至少 3 次有效观测且来自至少 2 个视角后才转为 `confirmed`.
- `candidate` 不进入巡检目标; 低置信度对象继续作为候选, 由语义优先级驱动再次观察.
- 对象字段: `id`, `category`, `position`, `score_max`, `score_mean`, `observations`, `position_covariance`, `first_seen`, `last_seen`, `status`, `priority`.

### 4.3 语义优先级

对象 $o$ 的类别权重为 $w_c$, 证据饱和度为 $\rho_o \in [0,1]$. 探索语义优先级:

$$P_o^{\mathrm{exp}} = w_c (1-\rho_o) \tag{1}$$

前沿 $f$ 的综合效用:

$$U(f) = \alpha \sum_{o \in \mathcal{O}(f)} P_o^{\mathrm{exp}} + \beta G(f) - \gamma d(f) \tag{2}$$

其中 $\mathcal O(f)$ 为从该前沿可达新视角覆盖的未确认或证据不足对象, $G(f)$ 为几何信息增益, $d(f)$ 为路径代价. 证据饱和后语义加成下降, 避免反复围观.

巡检优先级:

$$P_o^{\mathrm{ins}} = w_c \left(1 + \lambda(1-\rho_o)\right) \tag{3}$$

全局巡检目标:

$$\min \left( \sum_k P_{o_k}^{\mathrm{ins}} t_k + \mu L \right) \tag{4}$$

高优先级目标更早访问; 到达视点后需取得多次 YOLO 确认, 不能到点即走.

### 4.4 巡检视点与路线

1. 对每个可巡检 `confirmed` 对象, 在对象附近选择空闲栅格, 满足 footprint 加安全裕量, 且到对象有地图视线.
2. 不可达对象记录原因并排除.
3. 以视点间全局路径代价构造有向完全图, 从机器人当前位姿求解开环巡回路序.
4. 输出 `inspection_route.json`: 地图与语义地图哈希, 目标顺序, 视点位姿, 目标函数值与不可达原因.
5. 执行时局部绕行不改变路线目标顺序; 同一目标连续重试失败后标记跳过并记录原因.

### 4.5 多层代价地图与动态避障

| 范围 | 图层 | 数据源 | 作用 |
| --- | --- | --- | --- |
| 全局 | `static_layer` | 冻结 `/map` | 墙体与固定障碍 |
| 全局 | `inflation_layer` | footprint | 全局通行宽度 |
| 局部 | `static_layer` | 冻结地图滚动窗口 | 已知墙体 |
| 局部 | `obstacle_layer` | `/scan` | 激光平面内动态与未建图障碍; raytrace 清除 |
| 局部 | `voxel_layer` | `/perception/obstacle_points` | 低矮与悬空障碍 |
| 局部 | `inflation_layer` | 局部障碍与 footprint | 局部安全裕量 |
| 局部 | 时间持久层 | 局部障碍历史占据 | 动态障碍衰减代价 |
| 安全 | `nav2_collision_monitor` | `/scan` 与安全多边形 | 独立于代价地图的减速或停止 |

深度障碍点由共享过滤节点产生: 对齐深度与 `camera_info` -> 去地面, 高度裁剪, 距离裁剪, 降采样 -> `/perception/obstacle_points`. 仿真与实机使用同一节点与参数.

### 4.6 仿真与实机一致性

- 仿真平台为 PC 上的 ROS 2 Jazzy, Gazebo Harmonic 与 TurtleBot3 仿真包.
- 实机平台为 NX 上的同一 ROS 2 Jazzy 工作区, 实机驱动由 OpenCR, D435 与 RPLIDAR 提供.
- 两端接口话题名称, 类型, 坐标系, QoS 与频率写入同一 `robot_contract.yaml`.
- 仿真世界使用与实机同尺度的墙体, 门, 家具与对象布局, 加载 PBR 材质与光照减少图像域差异.
- 任务栈不得订阅 `/gazebo/*` 真值话题; 语义对象只能由相机图像检测得到.
- 日志字段与任务状态序列一致; 轨迹与时间允许不同.

### 4.7 仿真素材

| 来源 | 内容 | 使用方式 |
| --- | --- | --- |
| Gazebo Fuel | 家具, 门, 书架, 消防栓等模型 | 下载到 `sim/assets/fuel`, 记录许可证 |
| Poly Haven | CC0 HDRI 与 PBR 贴图 | 下载到 `sim/assets/polyhaven`; HDRI 转为 cubemap 或环境光照 |
| ambientCG | CC0 PBR 材质 | 下载到 `sim/assets/ambientcg` |
| 自建资产 | 机器人, 支架, 场地模型 | 入库 `sim/models` |

- 大文件不入库, 存入 `sim/assets/` 并备份到 `/media/ssd_backup/turtlebot3_sim_assets/`.
- `sim/assets_manifest.yaml` 记录来源 URL, 版本, 许可证, SHA-256 与本地路径.
- 运行时设置 `GZ_SIM_RESOURCE_PATH`, SDF 使用 `model://` 或相对 URI; 断网加载不得出现资源缺失.
- Gazebo Harmonic 使用 SDF `<material><pbr><metal>` 的 albedo, normal, roughness, metalness 贴图标签; 不直接使用 Gazebo Classic `.material` 脚本.

## 5. 实施计划

### 5.1 里程碑

| 编号 | 平台 | 目标 | 主要产物 | 计划文档 |
| --- | --- | --- | --- | --- |
| M1 | NX/PC | 环境与工具链基线 | 容器镜像, 工作区, TensorRT engine | `M1/reproduction.md`, `M1/revalidation.md` |
| M2 | NX | 传感器外部接口 | 外部接线, 驱动数据流, 可视化样本 | `M2/reproduction.md` |
| M3 | NX | 语义检测节点 | YOLOv8n TensorRT 检测与标注话题 | `M3/reproduction.md` |
| M4 | 仿真 | 仿真基础 | 接口契约, 仿真世界, 地图, 静态导航 | `M4/reproduction.md` |
| M5 | 仿真 | 探索与语义建图 | 项目类别 YOLO, 冻结地图, 语义地图 | `M5/reproduction.md` |
| M6 | 仿真 | 全流程巡检 | 巡检路线, 动态避障, 任务日志 | `M6/reproduction.md` |
| M7 | 实机 | 实机基础 | 接口, 实机地图, 实时性基线, 实机数据集 | `M7/reproduction.md` |
| M8 | 实机 | 实机探索与语义 | 实机冻结地图, 语义地图, 模型评价 | `M8/reproduction.md` |
| M9 | 实机 | 实机全流程巡检 | 实机路线, 巡检结果, 任务日志 | `M9/reproduction.md` |

阶段门禁定义: 某阶段"通过"指该阶段 `reproduction.md` 的验收条目全部满足, 对应日志已归档到 `experiments/logs/M<编号>/`, 且 `experiments.md` 记录实测值并标记通过. 确认方式为逐条执行该阶段验收命令并核对日志中预期输出. 任一验收项不满足时停止进入下一阶段, 修复后从失败项重跑.

| 当前阶段 | 进入下一阶段的条件 | 不满足时的动作 |
| --- | --- | --- |
| M1 | `M1/revalidation.md` 第 5 节全部验证通过, 日志归档, 临时镜像清理完成 | 停止 M2, 按 `troubleshooting.md` 修复后重跑失败项 |
| M2 | `M2/reproduction.md` M2.5.5 全部判据满足, 日志与样本归档 | 停止 M3, 修复后重跑失败项 |
| M3 | `M3/reproduction.md` M3.5 全部判据满足, 日志与 PNG 归档 | 停止 M4, 修复后重跑失败项 |
| M4 | `M4/reproduction.md` 验收 1 至 7 全部满足, `experiments/logs/M4/` 有对应日志 | 停止 M5, 修复后重跑失败项 |
| M5 | `M5/reproduction.md` M5.5 验收 1 至 6 全部满足, 日志归档 | 停止 M6, 补充数据或微调后重跑 M5 |
| M6 | `M6/reproduction.md` M6.6 验收 1 至 5 全部满足, 日志归档 | 停止 M7, 修复后重跑 M6 |
| M7 | `M7/reproduction.md` M7.5 验收 1 至 5 全部满足, 日志归档, 联合微调模型重新通过 M5 与 M6 | 停止 M8, 修复或补充实机数据后重跑 M7 及 M5 与 M6 仿真 |
| M8 | `M8/reproduction.md` M8.4 验收 1 至 5 全部满足, 日志归档 | 停止 M9, 修复后重跑 M8 |
| M9 | `M9/reproduction.md` M9.4 验收 1 至 5 全部满足, 日志归档 | 不进入完成状态, 按 `troubleshooting.md` 修复后重跑失败项 |

### 5.2 M4 仿真基础

建立同尺度 Gazebo Harmonic 世界与 TurtleBot3 模型, 冻结接口契约, 共享深度过滤节点, 固定路线 SLAM 建图, 保存地图与位姿图, localization 模式重定位, Nav2 已知地图静态导航. 验收: 断网加载无资源告警, 接口契约检查通过, 建图覆盖全部可达区域, 重定位后到达 3 个已知目标点, 任务栈不订阅 Gazebo 真值.

### 5.3 M5 仿真探索与语义

冻结项目类别与标注规范, 在 PBR 世界中采集图像并微调 YOLOv8n, 用同一模型执行仿真 RGB 检测. 语义建图记录候选与确认对象; 前沿效用使用探索语义优先级; 探索至没有可达前沿后冻结地图与语义地图. 验收: 逐类 YOLO 指标, 语义位置误差, 目标召回率, 语义优先级生效与冻图.

### 5.4 M6 仿真全流程巡检

读取 M5 冻结产物, 生成巡检视点并由巡检优先级目标求解全局路线. 已知地图巡检要求每个目标多次 YOLO 与深度确认. 局部代价地图启用完整多层图层与 Collision Monitor, 用穿越, 对向, 临时停留场景验证零碰撞与无死锁. 单入口执行完整状态链, 动态障碍不改变全局目标顺序.

### 5.5 M7 实机基础

M6 全部通过后接入 OpenCR, 底盘, D435 与 RPLIDAR, 使用同一接口契约与 Nav2 配置. 标定相机与雷达外参, 建立下位机控制与通信实时性基线, 复现实机固定路线建图, 重定位与 3 个已知目标点导航. 采集并标注实机语义数据集, 与仿真数据联合微调 YOLOv8n; 新模型先在仿真重新通过 M5 与 M6, 再进入 M8.

### 5.6 M8 实机探索与语义

使用 M7 联合微调并完成仿真回归的模型, 以与 M5 相同的 SLAM, 前沿探索, 语义建图与优先级配置执行实机探索. 语义只来自 D435 RGB 图像与 YOLO, 深度只用于投影. 探索至没有可达前沿后冻结实机地图与语义地图, 用独立实机测试集和人工测量完成验收.

### 5.7 M9 实机全流程巡检

使用与 M6 相同的规划器, 任务状态机, 多层代价地图, Collision Monitor 与阈值, 读取 M8 冻结产物. 先静态巡检, 再按与 M6 相同的动态场景加入人员障碍, 单入口完成全流程. 验收状态序列, 日志字段与产物结构与仿真一致, 动态场景零碰撞, 无死锁, 下位机实时性 p99 退化不超过 10%.

## 6. 验收与评价

| 对象 | 指标 |
| --- | --- |
| 探索 | 可达自由区域覆盖率, 无可达前沿, 探索完成时间, 地图与位姿图保存 |
| 语义检测 | 每类 Recall, Precision, mAP50; 测试集来自独立场景; 仿真与实机分别评价 |
| 语义地图 | 位置误差中位数与 90 分位, 指定目标召回率, 观测次数与置信度 |
| 语义优先级 | 探索阶段候选对象再次观察与确认情况; 巡检路线顺序与目标函数值 |
| 巡检 | 可巡检目标覆盖率, 每目标确认次数, 跳过目标与原因 |
| 动态避障 | 碰撞次数, 死锁, 场景通过时间, 最小安全距离 |
| 一致性 | 同一接口契约, 同一节点与参数结构, 状态序列与日志字段一致, 无真值输入 |
| 下位机 | 控制周期, `/cmd_vel` 到 `/odom` 延迟 p99, 通信丢失; 后续退化不超过 10% |

## 7. 风险与假设

| 风险 | 触发条件 | 备选 |
| --- | --- | --- |
| 自建类别 YOLO 指标不达标 | 任一类低于验收门限 | 增加仿真与实机标注, 延长微调, 调整输入分辨率; 不达标不进入下一步 |
| 仿真图像与实机图像差异大 | 仿真达标而实机测试不达标 | 增强 PBR 材质与光照随机化, 实机数据联合微调, 重新通过仿真 |
| 语义优先级导致反复观察 | 已确认对象仍被优先访问 | 证据饱和后清除语义加成; 用覆盖率与平均语义不确定性联合验收 |
| TX2 NX 算力不足 | 检测低于 5 Hz 或控制延迟超基线 | 降低相机频率, 优化 C++ 节点与点云降采样, 记录降级方案 |
| 深度点云把地面标为障碍 | 局部代价地图出现地板障碍 | 过滤节点去地面与高度裁剪; 参数仿真与实机一致 |
| 动态障碍残留导致死锁 | 局部地图代价未清除或时间持久层衰减过长 | 调整 raytrace 与衰减时间; 用动态场景门限检验 |
| 下位机实时性退化 | p99 相对 M7 基线退化超过 10% | 回退控制或通信配置, 检查串口与电源 |

## 8. 参考

文献 [2], [4], [5], [7], [9], [10] 与仿真工具资料 [S1] 至 [S9] 见 `references.md`.
