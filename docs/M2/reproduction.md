# M2 上位机与传感器硬件外部接口复现

本文是 M2 阶段的计划与复现文档: 完成现有底盘与传感器外部连接, 构建传感器驱动并验证设备数据交换. 器件外部接口依据见 `../references.md` 的 [H1] 至 [H4], 驱动包依据见 [H6], [H7]; 实测记录见同目录 `experiments.md`.

约定: 器件默认可正常工作, 不测电压, 电流, 通断, 外观等物理信息; M2 只完成外部接线, 驱动运行与数据交换验证. 接线前断开底盘电源, 不拆改现有电机与变压模块接线.

## M2.1 材料

| 编号   | 材料                  | 说明                                        | 数量 |
| ------ | --------------------- | ------------------------------------------- | ---- |
| M2-H01 | 12V 锂电池            | 现有底盘电池                                | 1    |
| M2-H02 | 变压模块              | 现有底盘模块, 12V 输入, 电机输出与 19V 输出 | 1    |
| M2-H03 | 底盘电机与现有接线    | 保持现有接线                                | 1 套 |
| M2-H04 | Jetson TX2 NX 及载板  | 现有上位机                                  | 1    |
| M2-H05 | Intel RealSense D435  | 含 USB-C 数据线                             | 1    |
| M2-H06 | RPLIDAR 与 USB 适配器 | 含 7 针通讯排线与 Micro-USB 转 USB-A 线     | 1 套 |
| M2-H07 | 安装支架与螺丝        | D435 与 RPLIDAR 固定                        | 1 套 |

## M2.2 外部接口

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

## M2.3 连接步骤

1. 固定 D435 支架与 RPLIDAR 支架, 调整视场方向, 整理线缆.
2. 保持现有底盘电机与变压模块接线不变; 12V 锂电池接入变压模块输入.
3. 变压模块 19V 输出接入 NX 载板 DC 输入.
4. D435 的 USB-C 数据线接入 NX 的 USB Type-A 端口.
5. 用配套 7 针通讯排线连接 RPLIDAR 模组与 USB 适配器; 用 Micro-USB 转 USB-A 线连接 USB 适配器与 NX USB Type-A 端口.
6. M2 不接 OpenCR 电源与信号线.

## M2.4 驱动构建

Dockerfile 已包含 `ros-jazzy-realsense2-camera` 与 `ros-jazzy-rplidar-ros`, 两者均为 ROS 2 Jazzy 二进制包, 无需源码构建. M2 构建日志写入执行端 `experiments/run/`, 通过后由 PC 复制到 `experiments/logs/M2/`. 在 NX 执行:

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

上述命令使用 PC 侧 Clash 代理 `192.168.60.1:7897` 访问 Ubuntu 与 ROS 软件源; 使用代理构建前确认 Clash 已监听 `0.0.0.0:7897`. 若 NX 可直连软件源, 可省略全部 `--build-arg`; 构建日志出现 `Ign:` 或 `Get:` 失败时再检查网络与代理配置.

## M2.5 数据交换实验与验收

以下实验均在 NX 仓库根执行, 日志输出到 `experiments/run/`, 通过后由 PC 复制到 `experiments/logs/M2/`. 顶部定义日志变量:

```bash
cd ~/TurtleBot3_TX2NX_ws
mkdir -p experiments/run
export M2_LOG_DIR=experiments/run
export M2_DATE=$(date +%F)
```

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

判据: 启动日志包含 `RealSense Node Is Up!`; 话题列表存在彩色图像话题与深度图像话题; 两者的 `hz` 均大于 0 并记录平均频率. 默认命名空间可能是 `/camera/camera/...` 或 `/camera/...`, 以实际 `ros2 topic list` 为准 [H6].

### M2.5.2 RPLIDAR 驱动与扫描数据流

RPLIDAR USB 适配器经 Micro-USB 转 USB-A 线接入 NX USB Type-A; Jazzy 的 `ros-jazzy-rplidar-ros` 提供 `rplidar_composition` 节点. 下例以 RPLIDAR A1/A2 的 115200 波特率为例, 串口设备按 NX 实际 `/dev/ttyUSB*` 替换:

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

判据: `ros2 topic list` 含 `/scan`; `/scan` 的 `hz` 大于 0 并记录平均频率; 启动日志无串口打开失败 [H7].

### M2.5.3 D435 可视化样本采集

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

输出文件写入 `experiments/run/`: `${M2_DATE}-m2-nx-d435-color.png`, `${M2_DATE}-m2-nx-d435-depth.png`. 判据: 命令退出码 0; 彩色 PNG 非空; 深度有效像素比例大于 0; 日志输出分辨率与深度有效比例.

### M2.5.4 RPLIDAR 可视化样本采集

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

输出文件写入 `experiments/run/`: `${M2_DATE}-m2-nx-rplidar-scan.csv`, `${M2_DATE}-m2-nx-rplidar-scan.png`. 判据: 命令退出码 0; CSV 中有限距离点数大于 0; 角度范围大于 0; 极坐标渲染 PNG 生成成功.

### M2.5.5 M2 验收

1. M2.5.1 至 M2.5.4 的命令日志, D435 彩色/深度 PNG 与 RPLIDAR 扫描 CSV/PNG 由 PC 整理归档到 `experiments/logs/M2/`, 保持文件日期前缀命名.
2. 实测频率, 深度有效比例, RPLIDAR 有限点数与日志文件名写入 `experiments.md`.
3. 任一构建或实验失败时停止, 记录到 `../troubleshooting.md`, 修复后重新执行该项.
