# M3 语义检测节点复现

目标: 构建 YOLOv8n TensorRT 检测节点, 与 D435 联合运行, 验证检测话题, 字段, 频率与标注图像. 设计依据见 `../design.md` 第 4.3 节与 4.4 节, D435 图像话题依据见 `../references.md` [H6], 模型资产来自 M1 阶段 `models/yolov8n.engine`, 实测结果见同目录 `experiments.md`.

## M3.1 步骤与产物

| 步骤 | 内容 | 产物或状态 | 依赖 |
| --- | --- | --- | --- |
| M3.2 | 前置条件, 接口与源码核对 | engine, 镜像, D435 话题与源码就绪 | M1, M2 完成 |
| M3.3 | 节点构建 | `install/semantic_detector/lib/semantic_detector/detector_node` | M3.2 |
| M3.4 | D435 与检测节点联合实验 | 检测话题, 字段, 频率日志与标注 PNG | M3.3 |
| M3.5 | 验收与归档 | 日志与 PNG 归档到 PC, 数值写入 `experiments.md` | M3.4 |
| M3.6 | 临时镜像清理 | 移除重建镜像留下的悬空旧镜像与停止的临时容器 | 需要执行过 M3.3.1 重建时 |

## M3.2 前置条件, 接口与源码

### M3.2.1 前置条件

1. M1 环境与工具链已完成, NX 上 `jazzy_minimal:arm64` 镜像可用, 宿主 TensorRT 库与头文件可挂载.
2. M2 D435 数据流实验通过, 容器可访问 D435 的彩色图像话题.
3. `models/yolov8n.engine` 存在且 M1 推理验证通过; 输入张量 `images` 为 `1x3x640x640`, 输出张量 `output0` 为 `1x84x8400`.
4. 当前 `jazzy_minimal:arm64` 镜像已包含 `ros-jazzy-vision-msgs` 依赖; 只有 `docker/jazzy_minimal/Dockerfile` 依赖变更时才需要按 M3.3 重建.

### M3.2.2 接口约定

| 接口     | 类型或路径                       | 说明                                                                                      | 依据     |
| -------- | -------------------------------- | ----------------------------------------------------------------------------------------- | -------- |
| 图像输入 | `/camera/camera/color/image_raw` | `sensor_msgs/msg/Image`, BGR/RGB 图像输入, 话题名为参数可覆盖                             | [H6]     |
| 模型     | `models/yolov8n.engine`          | TensorRT 8.2 FP16 engine, 输入 `images` 1x3x640x640, 输出 `output0` 1x84x8400             | M1       |
| 检测输出 | `/semantic_detector/detections`  | `vision_msgs/msg/Detection2DArray`, 每帧发布一次, 无检测时也发布空数组                    | 本阶段约定 |
| 标注输出 | `/semantic_detector/annotated_image` | `sensor_msgs/msg/Image`, 原图叠加检测框与类别编号/置信度标签, 无检测时输出原图            | 本阶段约定 |
| 参数     | `config/detector.yaml`           | `engine_path`, `confidence_threshold`, `nms_iou_threshold`, `max_detections`, `input_topic`, `output_topic`, `annotated_topic` | 本阶段约定 |

预处理与后处理的公式, 坐标变换与 NMS 定义见 `../design.md` 第 4.3 节.

### M3.2.3 源码结构与参数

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

| 文件 | 当前实现 |
| --- | --- |
| `src/detector_node.cpp` | 声明并读取 7 个参数; 读取 engine 并创建 `IRuntime`, `ICudaEngine`, `IExecutionContext` 与 CUDA stream; 订阅图像并同步完成预处理, 推理, 后处理, 发布检测数组与标注图 |
| `config/detector.yaml` | `engine_path: models/yolov8n.engine`, 输入话题 `/camera/camera/color/image_raw`, 输出话题 `/semantic_detector/detections`, 标注话题 `/semantic_detector/annotated_image`, `confidence_threshold: 0.25`, `nms_iou_threshold: 0.45`, `max_detections: 100` |
| `launch/detector.launch.py` | 启动 `detector_node`, 加载安装目录下的 `config/detector.yaml` |
| `CMakeLists.txt` | 编译依赖容器内 `/opt/cuda` 与只读挂载的 `/opt/host-include`; 链接 `cudart` 与 `libnvinfer.so.8`; 链接时搜索 `/opt/cuda/lib64`, `/opt/cuda/targets/aarch64-linux/lib`, `/usr/lib/aarch64-linux-gnu` 与 `/usr/lib/aarch64-linux-gnu/tegra` |
| `package.xml` | 依赖 `rclcpp`, `sensor_msgs`, `vision_msgs`, `cv_bridge` |

当前实现的边界:

1. 输入尺寸 640x640, 类别数 80, 输出通道 84, 锚点数 8400 为编译期常量; 节点只检查 engine 存在 `images` 与 `output0` 绑定名, 不校验绑定顺序与张量形状.
2. 绑定按 `{input_device_, output_device_}` 位置传给 `enqueueV2`; 当前 engine 的输入在输出之前. 更换 engine 后需核对这一点.
3. NMS 为 class-agnostic, 不同类别的重叠框会互相抑制; `class_id` 为十进制编号字符串, 标注标签为 `#<class_id> <score>`, 无类别名映射.
4. 每次图像回调同步推理, 订阅队列深度为 10; 节点不读取深度图, 不发布坐标变换.
5. 参数只在节点构造时读取一次; 运行中修改参数不会更新 engine 路径, 话题名或阈值.

### M3.2.4 容器挂载与运行路径

`semantic_detector` 不在镜像内编译, 构建与运行依赖下表的挂载. 命令中的源路径与容器路径必须一一对应, 否则 `CMakeLists.txt` 找不到头文件或运行时找不到库:

| 宿主机路径 | 容器路径 | 模式 | 用途 |
| --- | --- | --- | --- |
| `~/TurtleBot3_TX2NX_ws/src` | `/ros2_ws/src` | 读写 | 源码; 构建时使用 |
| `~/TurtleBot3_TX2NX_ws/build` | `/ros2_ws/build` | 读写 | colcon 构建目录 |
| `~/TurtleBot3_TX2NX_ws/install` | `/ros2_ws/install` | 读写 | 安装产物; 运行时加载 |
| `/usr/include/aarch64-linux-gnu` | `/opt/host-include` | 只读 | 构建时提供宿主 `NvInfer.h` |
| `/usr/local/cuda-10.2` | `/opt/cuda` | 只读 | CUDA 头文件与库; 构建与运行共用 |
| `~/TurtleBot3_TX2NX_ws/models` | `/ros2_ws/models` | 只读 | 运行时的 `yolov8n.engine` |
| `/usr/lib/aarch64-linux-gnu` | `/opt/host-lib` | 只读 | 运行时把 TensorRT 库链接到 `/opt/trt/lib` |
| `~/TurtleBot3_TX2NX_ws/scripts` | `/scripts` | 只读 | 样本采集脚本 |
| `~/TurtleBot3_TX2NX_ws/experiments/run` | `/logs` | 读写 | 容器内输出样本到 NX 临时目录 |

NVIDIA runtime 已把 `/usr/lib/aarch64-linux-gnu/tegra` 的图形栈库提供给容器; 运行命令另把 `/opt/trt/lib` 与 CUDA 库目录加入 `LD_LIBRARY_PATH`.

## M3.3 节点构建

### M3.3.1 当前镜像与重建条件

当前 `jazzy_minimal:arm64` 包含 `ros-jazzy-vision-msgs`, M3 直接使用该镜像. 仅当 `docker/jazzy_minimal/Dockerfile` 的依赖变更时才重建; 重建会覆盖同名标签, 旧镜像变为悬空镜像, 在 M3 验证通过后按 M3.6 清理. 重建日志写入 NX 的 `experiments/run/`, 执行重建时归档为 `YYYY-MM-DD-m3-nx-image-build.log`.

```bash
cd ~/TurtleBot3_TX2NX_ws
mkdir -p experiments/run
export M3_LOG_DIR=experiments/run
export M3_DATE=$(date +%F)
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

镜像内忽略 `semantic_detector`, 因为 TensorRT 头文件与库只在容器运行时挂载. 若 NX 可直连软件源, 可省略全部 `--build-arg`.

### M3.3.2 编译 semantic_detector

在 PC 完成源码修改后按 `../M1/revalidation.md` 第 1.9 节同步到 NX; 同步不记录 M3 日志. 以下命令在 NX 仓库根执行, 日志写入 NX 的 `experiments/run/`, 通过后归档为 `YYYY-MM-DD-m3-nx-detector-build.log`:

```bash
cd ~/TurtleBot3_TX2NX_ws
mkdir -p experiments/run
export M3_LOG_DIR=experiments/run
export M3_DATE=$(date +%F)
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

说明:

1. 构建只挂载源码, 构建目录, 安装目录与宿主机头文件, 不需要 GPU 设备, 因此不加 `--privileged` 与 `-v /dev:/dev`.
2. 判据: 命令退出码为 0, 日志出现 `Finished <<< semantic_detector`, 产物安装到 NX 工作区 `install/semantic_detector/`.

## M3.4 D435 与检测节点联合实验

以下命令在 NX 仓库根执行. 先在同一终端会话定义日志变量, 再运行联合实验. 日志写入 NX 的 `experiments/run/`, 通过后归档为 `YYYY-MM-DD-m3-nx-detector-stream.log`.

```bash
cd ~/TurtleBot3_TX2NX_ws
mkdir -p experiments/run
export M3_LOG_DIR=experiments/run
export M3_DATE=$(date +%F)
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

命令顺序与依据:

1. 把宿主 TensorRT 库链接到 `/opt/trt/lib`, 并设置 `LD_LIBRARY_PATH`, 使容器内 `detector_node` 可找到与宿主 TensorRT 8.2 匹配的库.
2. 先启动 D435 并等待 8 s, 再启动检测节点并等待 5 s, 使图像话题在节点订阅前已存在.
3. 依次记录话题列表, 相机频率, 单条检测消息, 检测频率与标注样本. 命令中的 `|| true` 只用于让采集继续执行, 判据仍按日志内容核对.
4. `scripts/capture_m3_visual.py` 在 `--require-detections` 下等待至少一条非空检测消息, 然后分别保存最近一帧标注图像与最近一条检测消息, 输出图像, 检测数量, 标签与边界框. 脚本不校验两条消息的 `header.stamp` 是否一致, 因此标签与图像的同帧关系不由脚本保证.
5. 判据: 节点启动日志显示 `Engine loaded` 与节点启动信息, 无 TensorRT 初始化失败; `/semantic_detector/detections` 话题存在且类型为 `vision_msgs/msg/Detection2DArray`; 消息包含可解析的 `results[].hypothesis.class_id` 与 `score`; `ros2 topic hz` 平均频率不低于 5 Hz; 采集脚本退出码为 0 并生成带检测框与标签的 `YYYY-MM-DD-m3-nx-annotated.png`.
6. 启动初期 `ros2 topic list` 可能尚未列出检测话题并出现发现警告, 以稍后的 `echo` 与 `hz` 结果为准; 处置见 `../troubleshooting.md` 第 7 节.

## M3.5 验收与归档

1. 构建与联合实验日志, 标注 PNG 由 PC 按 `../M1/revalidation.md` 第 5.1 节的归档步骤复制到 `experiments/logs/M3/`, 保持原文件名.
2. 判据全部满足后, 在 PC 将实测值, 偏差与日志文件名写入同目录 `experiments.md`. 当前已归档日志与实测数值见 `experiments.md`.
3. 重新执行时只保留一份代表日志; 归档前核对日志名与 `experiments.md` 的日志索引.
4. 任一构建或实验失败时停止后续步骤, 按 `../troubleshooting.md` 记录并修复, 修复后重新执行该项. 只有支撑结论或偏差分析的失败日志才归档, 其余失败日志保留在执行端 `experiments/run/`.

## M3.6 临时镜像清理

执行过 M3.3.1 镜像重建且 M3.5 全部通过后, 在 NX 清理旧悬空镜像与已停止的临时容器, 保留当前 `jazzy_minimal:arm64` 与 `ros:jazzy-ros-base`:

```bash
cd ~/TurtleBot3_TX2NX_ws
docker container prune -f
docker image prune -f
docker system df
```

不执行 `docker image prune -a`, `docker system prune -a` 或 `docker builder prune`. 未执行镜像重建时, 只需确认 `--rm` 容器已随命令退出而移除.
