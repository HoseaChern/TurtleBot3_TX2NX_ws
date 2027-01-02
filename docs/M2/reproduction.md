# M2 上位机与传感器硬件外部接口复现

目标: 完成底盘与传感器外部连接, 构建含驱动的容器镜像, 验证 D435 与 RPLIDAR 数据流并采集可视化样本. 设计依据见 `../design.md` 第 4.2 节, 器件外部接口依据见 `../references.md` 的 [H1] 至 [H7], 实测结果见同目录 `experiments.md`.

约定: 器件默认可正常工作, 不测电压, 电流, 通断, 外观等物理信息; 只完成外部接线, 驱动运行与数据交换验证. 接线前断开底盘电源, 不拆改现有电机与变压模块接线.

## M2.1 步骤与产物

| 步骤 | 内容 | 产物或状态 | 依赖 |
| --- | --- | --- | --- |
| M2.2 | 材料与前置条件 | 硬件, M1 环境与仓库同步就绪 | M1 完成 |
| M2.3 | 外部接口与连接 | 供电, USB 与网络连接完成 | M2.2 |
| M2.4 | 驱动镜像构建 | 符合 M2.4.1 组成的 `jazzy_minimal:arm64` | M2.3 |
| M2.5.1, M2.5.2 | 数据流实验 | 彩色, 深度与 `/scan` 话题频率日志 | M2.4 |
| M2.5.3, M2.5.4 | 可视化样本采集 | D435 彩色/深度 PNG, RPLIDAR CSV/PNG | M2.5.1, M2.5.2 |
| M2.5.5 | 验收与归档 | 日志与样本归档到 PC, 数值写入 `experiments.md` | 上述全部通过 |
| M2.6 | 临时镜像与容器清理 | 移除旧镜像层与停止的临时容器, 保留当前镜像 | M2.5.5 |

## M2.2 材料与前置条件

前置条件:

1. M1 已完成, NX 上 `jazzy_minimal:arm64` 镜像可用, NX 与 PC 工作区已按 `../M1/revalidation.md` 第 1.9 节同步.
2. PC 侧时钟与 NX 已按 `../M1/revalidation.md` 第 1.4 节校准, PC 代理已按第 1.1 节启动, NX 可经 `192.168.60.1:7897` 访问代理.
3. NX 已断电, 准备接线.

材料:

| 编号   | 材料                  | 说明                                        | 数量 |
| ------ | --------------------- | ------------------------------------------- | ---- |
| M2-H01 | 12V 锂电池            | 现有底盘电池                                | 1    |
| M2-H02 | 变压模块              | 现有底盘模块, 12V 输入, 电机输出与 19V 输出 | 1    |
| M2-H03 | 底盘电机与现有接线    | 保持现有接线                                | 1 套 |
| M2-H04 | Jetson TX2 NX 及载板  | 现有上位机                                  | 1    |
| M2-H05 | Intel RealSense D435  | 含 USB-C 数据线                             | 1    |
| M2-H06 | RPLIDAR 与 USB 适配器 | 含 7 针通讯排线与 Micro-USB 转 USB-A 线     | 1 套 |
| M2-H07 | 安装支架与螺丝        | D435 与 RPLIDAR 固定                        | 1 套 |

## M2.3 外部接口与连接

| 链路                      | 源端外部接口            | 目标端外部接口               | 连接内容                                                              | 依据         |
| ------------------------- | ----------------------- | ---------------------------- | --------------------------------------------------------------------- | ------------ |
| 电池到变压模块            | 12V 锂电池输出连接器    | 变压模块输入连接器           | 直流电源输入                                                          | 现有底盘接线 |
| 变压模块到电机            | 变压模块电机输出        | 现有电机接线                 | 保持既有连接                                                          | 现有底盘接线 |
| 变压模块到 NX             | 变压模块 19V 输出连接器 | NX 载板 DC 输入              | 19V 直流供电; TX2 NX 套件 DC 输入 9 至 19V, 模块 VDD_IN 由载板转换 5V | [H1], [H2]   |
| NX 到 D435                | NX USB Type-A           | D435 USB Type-C              | USB 数据与 VBUS 供电, 无需外部电源                                    | [H3]         |
| NX 到 RPLIDAR             | NX USB Type-A           | RPLIDAR USB 适配器 Micro-USB | 通过 Micro-USB 转 USB-A 线连接; USB 5V 供电与 USB 转串口通信          | [H4]         |
| RPLIDAR 模组到 USB 适配器 | RPLIDAR 7 针接口        | USB 适配器 7 针接口          | 套件配套 7 针通讯排线, 由适配器提供模组电源                           | [H4]         |
| PC 到 NX                  | PC `enp8s0`             | NX `eth0` RJ45               | 千兆以太网直连网线                                                    | M1 已验证    |
| OpenCR                    | 不在 M2 接线            | 不适用                       | 底盘未预留 OpenCR 供电支路; OpenCR 外部接口不在当前阶段处理           | [H5]         |

连接步骤:

1. 固定 D435 支架与 RPLIDAR 支架, 调整视场方向, 整理线缆.
2. 保持现有底盘电机与变压模块接线不变; 12V 锂电池接入变压模块输入.
3. 变压模块 19V 输出接入 NX 载板 DC 输入. 接入前核实载板铭牌允许的输入范围 [H2].
4. D435 的 USB-C 数据线接入 NX 的 USB Type-A 端口. 当前实测设备以 USB 2.1 端口连接, 驱动会给出降速告警; 若需 USB 3 带宽, 检查线缆与端口.
5. 用配套 7 针通讯排线连接 RPLIDAR 模组与 USB 适配器; 用 Micro-USB 转 USB-A 线连接 USB 适配器与 NX USB Type-A 端口.
6. M2 不接 OpenCR 电源与信号线. 接线完成后上电, 确认 NX 启动并恢复网络.

## M2.4 驱动镜像构建

### M2.4.1 当前镜像组成

`jazzy_minimal:arm64` 由 `docker/jazzy_minimal/Dockerfile` 定义, 当前组成如下:

| 组成部分 | 当前配置 | 作用 |
| --- | --- | --- |
| 基础系统 | `ros:jazzy-ros-base` | 提供 Ubuntu 24.04 与 ROS 2 Jazzy 基础库, `rclcpp` 与 `ros2` 命令 |
| 中间件 | `ros-jazzy-rmw-cyclonedds-cpp`, `RMW_IMPLEMENTATION=rmw_cyclonedds_cpp` | 指定 CycloneDDS 为 ROS 2 RMW, 话题通信使用 CycloneDDS |
| D435 驱动 | `ros-jazzy-realsense2-camera` 及依赖 `ros-jazzy-librealsense2`, `ros-jazzy-realsense2-camera-msgs`, `ros-jazzy-image-transport`, `ros-jazzy-cv-bridge` | 启动 `realsense2_camera` 节点, 发布 D435 彩色与深度图像话题, 供 M2 与 M3 使用 |
| RPLIDAR 驱动 | `ros-jazzy-rplidar-ros` | 启动 `rplidar_composition` 节点, 发布 `/scan`, 供 M2 使用 |
| 检测消息 | `ros-jazzy-vision-msgs` | 提供 `vision_msgs/msg/Detection2DArray`, 供 M3 检测节点发布结果 |
| GPU 运行时 | `NVIDIA_VISIBLE_DEVICES=all`, `NVIDIA_DRIVER_CAPABILITIES=all` | 声明容器可见全部 GPU 设备与驱动能力, 由 NVIDIA runtime 挂载宿主 CUDA 与 TensorRT |
| Tegra 库路径 | `LD_LIBRARY_PATH=/usr/lib/aarch64-linux-gnu/tegra` | 运行时加载宿主提供的 Tegra 图形栈库, 供 TensorRT 依赖使用 |
| 工作区与源码 | `WORKDIR /ros2_ws`, `COPY src/ /ros2_ws/src/` | 镜像内包含当前源码副本; M3 运行时以卷覆盖 `/ros2_ws/src`, build 与 install |
| 镜像内构建 | `colcon build --packages-ignore semantic_detector` | 编译 `minimal_test`; 忽略需要宿主机 TensorRT 头文件的 `semantic_detector` |
| 入口脚本 | `/entrypoint.sh` | 加载 `/opt/ros/jazzy/setup.bash` 与 `/ros2_ws/install/setup.bash`, 将 `/usr/lib/aarch64-linux-gnu/tegra` 置于 `LD_LIBRARY_PATH` 前, 再执行容器命令 |
| 默认命令 | `CMD ["bash"]` | 未指定命令时进入 shell |

### M2.4.2 构建命令

以下命令在 NX 的同一终端会话执行, 先定义日志变量再构建. 构建日志写入 NX 的 `experiments/run/`, 通过后由 PC 复制到 `experiments/logs/M2/`, 归档名称为 `YYYY-MM-DD-m2-nx-image-build.log`. `docker build` 会用新镜像覆盖 `jazzy_minimal:arm64` 标签, 被覆盖标签的旧镜像变为悬空镜像, 在 M2 验证通过后按 M2.6 清理.

```bash
cd ~/TurtleBot3_TX2NX_ws
mkdir -p experiments/run
export M2_LOG_DIR=experiments/run
export M2_DATE=$(date +%F)
set -o pipefail
docker build \
  --build-arg HTTP_PROXY=http://192.168.60.1:7897 \
  --build-arg HTTPS_PROXY=http://192.168.60.1:7897 \
  --build-arg http_proxy=http://192.168.60.1:7897 \
  --build-arg https_proxy=http://192.168.60.1:7897 \
  --build-arg NO_PROXY=localhost,127.0.0.1,::1 \
  -t jazzy_minimal:arm64 -f docker/jazzy_minimal/Dockerfile . \
  2>&1 | tee "$M2_LOG_DIR/$M2_DATE-m2-nx-image-build.log"
```

说明:

1. 上述命令使用 PC 侧 Clash 代理 `192.168.60.1:7897` 访问 Ubuntu 与 ROS 软件源. 构建前确认 Clash 已监听 `0.0.0.0:7897`; 若 NX 可直连软件源, 可省略全部 `--build-arg`.
2. 构建日志出现 `Ign:` 或 `Get:` 失败时, 按 `../troubleshooting.md` 第 5 节检查网络与代理配置.
3. 判据: 命令退出码为 0, `jazzy_minimal:arm64` 生成成功, 日志包含三个 ROS 包的安装记录.

## M2.5 数据交换实验与验收

以下实验均在 NX 仓库根执行. 先在 NX 同一终端会话执行本节命令定义日志变量; 后续各小节依赖这两个变量, 换终端后需重新执行:

```bash
cd ~/TurtleBot3_TX2NX_ws
mkdir -p experiments/run
export M2_LOG_DIR=experiments/run
export M2_DATE=$(date +%F)
```

各实验的日志先写入 NX 的 `experiments/run/`, 通过后由 PC 复制到 `experiments/logs/M2/`. 每个命令块都在 NX 宿主执行, 容器内命令通过 heredoc 传入.

### M2.5.1 D435 驱动与 RGB/深度数据流

```bash
set -o pipefail
docker run -i --rm --name m2-d435 --network host \
  --privileged -v /dev:/dev \
  jazzy_minimal:arm64 bash <<'EOF' 2>&1 | tee "$M2_LOG_DIR/$M2_DATE-m2-nx-d435-stream.log"
    ros2 launch realsense2_camera rs_launch.py > /tmp/m2-d435.log 2>&1 &
    node_pid=$!
    sleep 8
    ros2 topic list
    color_topic=$(ros2 topic list | grep "/color/image_raw$" | head -n 1)
    depth_topic=$(ros2 topic list | grep "/depth/image_rect_raw$" | head -n 1)
    echo "color_topic=$color_topic"
    echo "depth_topic=$depth_topic"
    if [ -n "$color_topic" ]; then
      timeout 10s ros2 topic hz "$color_topic" || true
    fi
    if [ -n "$depth_topic" ]; then
      timeout 10s ros2 topic hz "$depth_topic" || true
    fi
    kill -INT "$node_pid" 2>/dev/null || true
    for _ in $(seq 1 50); do
      kill -0 "$node_pid" 2>/dev/null || break
      sleep 0.1
    done
    kill -KILL "$node_pid" 2>/dev/null || true
    wait "$node_pid" 2>/dev/null || true
    echo "=== d435 launch log ==="
    cat /tmp/m2-d435.log
    if [ -z "$color_topic" ] || [ -z "$depth_topic" ]; then
      exit 1
    fi
EOF
```

说明:

1. `--privileged -v /dev:/dev` 使容器内驱动可访问 NX 的 USB 设备; `--network host` 使 ROS 2 话题走宿主网络.
2. 驱动启动后等待 8 s 再列出话题, 避免节点尚未发布时误判. 默认命名空间可能是 `/camera/camera/...` 或 `/camera/...`, 以 `ros2 topic list` 为准 [H6].
3. 判据: 启动日志包含 `RealSense Node Is Up!`; 话题列表存在彩色图像话题与深度图像话题; 两者 `ros2 topic hz` 均大于 0 并记录平均频率.

### M2.5.2 RPLIDAR 驱动与扫描数据流

```bash
set -o pipefail
docker run -i --rm --name m2-rplidar --network host \
  --privileged -v /dev:/dev \
  jazzy_minimal:arm64 bash <<'EOF' 2>&1 | tee "$M2_LOG_DIR/$M2_DATE-m2-nx-rplidar-scan.log"
    ls -l /dev/ttyUSB* || true
    ros2 run rplidar_ros rplidar_composition --ros-args \
      -p serial_port:=/dev/ttyUSB0 -p serial_baudrate:=115200 \
      -p frame_id:=laser -p angle_compensate:=true > /tmp/m2-rplidar.log 2>&1 &
    node_pid=$!
    sleep 10
    ros2 topic list
    scan_topic=$(ros2 topic list | grep -x "/scan" || true)
    echo "scan_topic=$scan_topic"
    if [ -n "$scan_topic" ]; then
      timeout 10s ros2 topic hz /scan || true
    fi
    kill -INT "$node_pid" 2>/dev/null || true
    for _ in $(seq 1 50); do
      kill -0 "$node_pid" 2>/dev/null || break
      sleep 0.1
    done
    kill -KILL "$node_pid" 2>/dev/null || true
    wait "$node_pid" 2>/dev/null || true
    echo "=== rplidar launch log ==="
    cat /tmp/m2-rplidar.log
    if [ -z "$scan_topic" ]; then
      exit 1
    fi
EOF
```

说明:

1. 下例以 RPLIDAR A1/A2 的 115200 波特率为例, 串口设备按 NX 实际 `/dev/ttyUSB*` 替换; 命令先列出 `/dev/ttyUSB*` 供核对. Jazzy 的 `ros-jazzy-rplidar-ros` 提供 `rplidar_composition` 节点 [H7].
2. 判据: `ros2 topic list` 含 `/scan`; `/scan` 的 `ros2 topic hz` 大于 0 并记录平均频率; 启动日志无串口打开失败.

### M2.5.3 D435 可视化样本采集

`scripts/capture_m2_visual.py` 在 `d435` 模式下分别缓存最近一帧彩色图与深度图, 两项都到达后写出彩色 PNG 与深度伪彩色 PNG, 并输出深度有效像素比例. 统计与伪彩映射定义见 `../design.md` 第 4.2.1 节. 脚本不校验彩色与深度图像的时间戳, 样本用于数据流存在性验证.

```bash
set -o pipefail
docker run -i --rm --name m2-d435-visual --network host \
  --privileged -v /dev:/dev \
  -v ~/TurtleBot3_TX2NX_ws/scripts:/scripts \
  -v ~/TurtleBot3_TX2NX_ws/experiments/run:/logs \
  -e M2_DATE="$M2_DATE" \
  jazzy_minimal:arm64 bash <<'EOF' 2>&1 | tee "$M2_LOG_DIR/$M2_DATE-m2-nx-d435-visual.log"
    ros2 launch realsense2_camera rs_launch.py > /tmp/m2-d435-visual.log 2>&1 &
    node_pid=$!
    sleep 8
    python3 /scripts/capture_m2_visual.py --mode d435 --output-dir /logs --prefix "${M2_DATE}-m2-nx"
    capture_rc=$?
    kill -INT "$node_pid" 2>/dev/null || true
    for _ in $(seq 1 50); do
      kill -0 "$node_pid" 2>/dev/null || break
      sleep 0.1
    done
    kill -KILL "$node_pid" 2>/dev/null || true
    wait "$node_pid" 2>/dev/null || true
    echo "=== d435 visual launch log ==="
    cat /tmp/m2-d435-visual.log
    exit "$capture_rc"
EOF
```

输出文件写入 NX 的 `experiments/run/`: `${M2_DATE}-m2-nx-d435-color.png`, `${M2_DATE}-m2-nx-d435-depth.png`. 判据: 命令退出码 0; 彩色 PNG 非空; 深度有效像素比例大于 0; 日志输出分辨率与深度有效比例.

### M2.5.4 RPLIDAR 可视化样本采集

`scripts/capture_m2_visual.py` 在 `rplidar` 模式下缓存最近一条 `/scan`, 写出全部扫描点的 CSV 与极坐标渲染 PNG, 并输出有限点数与角度跨度. 有限点定义与坐标映射见 `../design.md` 第 4.2.2 节.

```bash
set -o pipefail
docker run -i --rm --name m2-rplidar-visual --network host \
  --privileged -v /dev:/dev \
  -v ~/TurtleBot3_TX2NX_ws/scripts:/scripts \
  -v ~/TurtleBot3_TX2NX_ws/experiments/run:/logs \
  -e M2_DATE="$M2_DATE" \
  jazzy_minimal:arm64 bash <<'EOF' 2>&1 | tee "$M2_LOG_DIR/$M2_DATE-m2-nx-rplidar-visual.log"
    ros2 run rplidar_ros rplidar_composition --ros-args \
      -p serial_port:=/dev/ttyUSB0 -p serial_baudrate:=115200 \
      -p frame_id:=laser -p angle_compensate:=true > /tmp/m2-rplidar-visual.log 2>&1 &
    node_pid=$!
    sleep 10
    python3 /scripts/capture_m2_visual.py --mode rplidar --output-dir /logs --prefix "${M2_DATE}-m2-nx"
    capture_rc=$?
    kill -INT "$node_pid" 2>/dev/null || true
    for _ in $(seq 1 50); do
      kill -0 "$node_pid" 2>/dev/null || break
      sleep 0.1
    done
    kill -KILL "$node_pid" 2>/dev/null || true
    wait "$node_pid" 2>/dev/null || true
    echo "=== rplidar visual launch log ==="
    cat /tmp/m2-rplidar-visual.log
    exit "$capture_rc"
EOF
```

输出文件写入 NX 的 `experiments/run/`: `${M2_DATE}-m2-nx-rplidar-scan.csv`, `${M2_DATE}-m2-nx-rplidar-scan.png`. 判据: 命令退出码 0; CSV 中有限距离点数大于 0; 角度范围大于 0; 极坐标渲染 PNG 生成成功.

### M2.5.5 验收与归档

1. M2.4 与 M2.5.1 至 M2.5.4 的命令日志, D435 彩色/深度 PNG 与 RPLIDAR 扫描 CSV/PNG 由 PC 按 `../M1/revalidation.md` 第 5.1 节的归档步骤复制到 `experiments/logs/M2/`, 保持原文件名与日期前缀.
2. 判据全部满足后, 在 PC 将实测频率, 深度有效比例, RPLIDAR 有限点数, 角度跨度与日志文件名写入同目录 `experiments.md`.
3. 当前已归档日志与实测数值见 `experiments.md`; 重新执行时只保留一份代表日志, 归档前核对文件名与日志索引.
4. 任一构建或实验失败时停止后续步骤, 按 `../troubleshooting.md` 记录并修复, 修复后重新执行该项. 只有支撑结论或偏差分析的失败日志才归档, 其余失败日志保留在执行端 `experiments/run/`.

## M2.6 临时镜像与容器清理

M2.5.5 全部通过并完成日志归档后执行. 清理同名重建 `jazzy_minimal:arm64` 后留下的旧悬空镜像, 以及已停止的临时容器; 保留当前 `jazzy_minimal:arm64` 与 `ros:jazzy-ros-base`:

```bash
cd ~/TurtleBot3_TX2NX_ws
docker container prune -f
docker image prune -f
docker system df
```

不执行 `docker image prune -a`, `docker system prune -a` 或 `docker builder prune`, 避免删除当前镜像与构建缓存. 若验证尚未通过, 不要执行清理, 以保留旧镜像用于回退.
