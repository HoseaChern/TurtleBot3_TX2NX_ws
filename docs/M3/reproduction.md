# M3 语义检测节点计划与复现

本文是 M3 阶段的计划与复现文档, 定义语义检测节点的外部接口, 构建步骤, 实验命令与验收. 实测记录见同目录 `experiments.md`; 输入图像话题依据见 `../references.md` [H6]; 模型资产来自 M1 阶段 `models/yolov8n.engine`.

器件与模型默认正常, M3 不重复验证上电与物理连接; 不另建验证文档. M3 的构建与实验过程均捕获日志.

## M3.1 前置条件

1. M1 环境与工具链已完成, NX 上 `jazzy_minimal:arm64` 镜像可用.
2. M2 D435 数据流实验通过, 容器可访问 D435 的彩色图像话题.
3. `models/yolov8n.engine` 存在且 M1 推理验证通过; 输入张量 `images` 为 1x3x640x640, 输出张量 `output0` 为 1x84x8400.
4. `docker/jazzy_minimal/Dockerfile` 已包含 `ros-jazzy-vision-msgs` 依赖.

## M3.2 接口约定

| 接口     | 类型或路径                       | 说明                                                                                      | 依据     |
| -------- | -------------------------------- | ----------------------------------------------------------------------------------------- | -------- |
| 图像输入 | `/camera/camera/color/image_raw` | `sensor_msgs/msg/Image`, BGR/RGB 图像输入, 话题名为参数可覆盖                             | [H6]     |
| 模型     | `models/yolov8n.engine`          | TensorRT 8.2 FP16 engine, 输入 `images` 1x3x640x640, 输出 `output0` 1x84x8400             | M1       |
| 检测输出 | `/semantic_detector/detections`  | `vision_msgs/msg/Detection2DArray`, 每帧发布一次, 无检测时也发布空数组                    | 本文约定 |
| 标注输出 | `/semantic_detector/annotated_image` | `sensor_msgs/msg/Image`, 原图叠加检测框与类别编号/置信度标签, 无检测时输出原图            | 本文约定 |
| 参数     | `config/detector.yaml`           | `engine_path`, `confidence_threshold`, `nms_iou_threshold`, `max_detections`, `input_topic`, `output_topic`, `annotated_topic` | 本文约定 |

预处理与后处理约定:

1. 将输入图像按 letterbox 缩放到 640x640, 填充区域取 114, 记录缩放比例与左上偏移.
2. 图像转为 RGB, 归一化 $x_{norm} = x / 255$, 按 NCHW 排列为 1x3x640x640.
3. 输出 `output0` 形状 1x84x8400, 前 4 维为边界框中心与宽高, 后 80 维为 COCO 类别分数; 置信度低于 `confidence_threshold` 的候选丢弃.
4. 按 `nms_iou_threshold` 做 NMS, 将框坐标反变换到原图像素坐标后写入 `Detection2DArray`: `class_id` 为类别编号, `score` 为类别置信度, 边界框为中心与尺寸.

## M3.3 源码结构

ROS 2 包按 `ros2 pkg create` 约定创建, 源码位于 `src/semantic_detector/`:

```text
src/semantic_detector/
├── .clangd
├── CMakeLists.txt
├── LICENSE
├── package.xml
├── config/
│   └── detector.yaml
├── launch/
│   └── detector.launch.py
└── src/
    └── detector_node.cpp
```

`package.xml` 依赖 `rclcpp`, `sensor_msgs`, `vision_msgs`, `cv_bridge`; `detector_node.cpp` 实现图像订阅, TensorRT engine 加载与推理, 后处理, 检测话题与标注图像话题发布; `detector.launch.py` 加载 `config/detector.yaml`.

## M3.4 构建

PC 与 NX 各自定义日志变量, 构建日志写入执行端 `experiments/run/`:

```bash
mkdir -p experiments/run
export M3_LOG_DIR=experiments/run
export M3_DATE=$(date +%F)
```

在 PC 完成源码修改后按 `../M1/revalidation.md` 第 1.3 节同步到 NX; 同步不记录 M3 日志. 当 M2 已构建的 `jazzy_minimal:arm64` 已包含 `ros-jazzy-vision-msgs` 时复用该镜像, 仅当镜像依赖变更时才重建; 重建命令如下 (`Dockerfile` 内忽略 `semantic_detector`, 因为 TensorRT 头文件与库只在容器运行时挂载). 下列 `--build-arg` 用于经 PC Clash 代理访问软件源; 若 NX 可直连软件源, 可省略全部 `--build-arg`:

```bash
cd ~/TurtleBot3_TX2NX_ws
set -o pipefail
docker build \
  --build-arg HTTP_PROXY=http://192.168.60.1:7897 \
  --build-arg HTTPS_PROXY=http://192.168.60.1:7897 \
  --build-arg http_proxy=http://192.168.60.1:7897 \
  --build-arg https_proxy=http://192.168.60.1:7897 \
  --build-arg NO_PROXY=localhost,127.0.0.1,::1 \
  -t jazzy_minimal:arm64 -f docker/jazzy_minimal/Dockerfile . \
  2>&1 | tee "$M3_LOG_DIR/$M3_DATE-m3-nx-image-build.log"
```

在 NX 挂载源码, 构建产物目录与宿主 TensorRT/CUDA 头文件, 编译 `semantic_detector`:

```bash
set -o pipefail
docker run -i --rm --network host \
  -v ~/TurtleBot3_TX2NX_ws/src:/ros2_ws/src \
  -v ~/TurtleBot3_TX2NX_ws/build:/ros2_ws/build \
  -v ~/TurtleBot3_TX2NX_ws/install:/ros2_ws/install \
  -v /usr/include/aarch64-linux-gnu:/opt/host-include:ro \
  -v /usr/local/cuda-10.2:/opt/cuda:ro \
  jazzy_minimal:arm64 bash <<'EOF' 2>&1 | tee "$M3_LOG_DIR/$M3_DATE-m3-nx-detector-build.log"
    source /opt/ros/jazzy/setup.bash
    colcon build --packages-select semantic_detector
EOF
```

判据: 若执行镜像重建则退出码为 0 且 `jazzy_minimal:arm64` 生成成功; `semantic_detector` 编译退出码为 0 并安装到 NX 工作区 `install/`.

## M3.5 检测节点实验与验收

在 NX 执行 D435 与检测节点联合实验, 日志写入执行端 `experiments/run/`:

```bash
set -o pipefail
docker run -i --rm --name m3-detector --network host \
  --privileged -v /dev:/dev \
  -v ~/TurtleBot3_TX2NX_ws/src:/ros2_ws/src \
  -v ~/TurtleBot3_TX2NX_ws/build:/ros2_ws/build \
  -v ~/TurtleBot3_TX2NX_ws/install:/ros2_ws/install \
  -v ~/TurtleBot3_TX2NX_ws/models:/ros2_ws/models:ro \
  -v /usr/local/cuda-10.2:/opt/cuda:ro \
  -v /usr/lib/aarch64-linux-gnu:/opt/host-lib:ro \
  -v ~/TurtleBot3_TX2NX_ws/scripts:/scripts:ro \
  -v ~/TurtleBot3_TX2NX_ws/experiments/run:/logs \
  jazzy_minimal:arm64 bash <<'EOF' 2>&1 | tee "$M3_LOG_DIR/$M3_DATE-m3-nx-detector-stream.log"
    mkdir -p /opt/trt/lib
    for lib in /opt/host-lib/libnvinfer*.so.8 /opt/host-lib/libnvonnxparser*.so.8 /opt/host-lib/libnvparsers*.so.8 /opt/host-lib/libcudnn*.so.8; do
      [ -e "$lib" ] && ln -sf "$lib" "/opt/trt/lib/${lib##*/}"
    done
    export LD_LIBRARY_PATH=/opt/trt/lib:/opt/cuda/lib64:/opt/cuda/targets/aarch64-linux/lib:${LD_LIBRARY_PATH}
    ros2 launch realsense2_camera rs_launch.py > /tmp/m3-d435.log 2>&1 &
    d435_pid=$!
    sleep 8
    ros2 launch semantic_detector detector.launch.py > /tmp/m3-detector.log 2>&1 &
    det_pid=$!
    sleep 5
    ros2 topic list
    timeout 10s ros2 topic hz /camera/camera/color/image_raw || true
    timeout 10s ros2 topic echo /semantic_detector/detections --once || true
    timeout 15s ros2 topic hz /semantic_detector/detections || true
    python3 /scripts/capture_m3_visual.py --output-dir /logs --prefix "$(date +%F)-m3-nx" --require-detections
    capture_rc=$?
    kill -INT "$det_pid" "$d435_pid" 2>/dev/null || true
    for _ in $(seq 1 50); do
      kill -0 "$det_pid" 2>/dev/null || break
      sleep 0.1
    done
    kill -KILL "$det_pid" "$d435_pid" 2>/dev/null || true
    wait "$det_pid" "$d435_pid" 2>/dev/null || true
    echo "=== d435 log ==="
    cat /tmp/m3-d435.log
    echo "=== detector log ==="
    cat /tmp/m3-detector.log
    exit "$capture_rc"
EOF
```

判据:

1. 节点启动日志显示 engine 加载成功, 无 TensorRT 初始化失败.
2. `/semantic_detector/detections` 话题存在, 消息类型为 `vision_msgs/msg/Detection2DArray`.
3. `ros2 topic echo` 输出包含可解析字段; 场景中有目标时 `detections[].results[]` 中可读到类别编号与置信度分数.
4. `ros2 topic hz /semantic_detector/detections` 平均频率不低于 5 Hz.
5. `scripts/capture_m3_visual.py` 在 `--require-detections` 下输出 `YYYY-MM-DD-m3-nx-annotated.png`, 图像包含与检测结果对应的矩形框及类别编号/置信度标签, 命令退出码为 0.
6. 实验日志, 标注图像与构建日志归档到 PC 的 `experiments/logs/M3/`, 实测值与日志名写入 `experiments.md`.

任一构建或实验失败时停止并记录到 `../troubleshooting.md`, 修复后重新执行该项.
