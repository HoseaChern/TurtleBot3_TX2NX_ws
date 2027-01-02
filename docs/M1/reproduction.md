# M1 环境与工具链基线复现

以下命令会清空 NVMe 分区表, 删除旧 Docker 数据目录并重装软件包, 只在首次部署或明确重建时按 M1.2 至 M1.5 顺序执行; 日常复核执行 `revalidation.md`. 材料准备与系统配置不捕获日志; 验证与归档见 `revalidation.md` 与 `experiments.md`, 判据见 `../design.md` 第 5 节, 故障处置见 `../troubleshooting.md`.

约定: PC 与 NX 登录用户名均为 `changli`; 直连网段 `192.168.60.0/24`, PC 侧 `192.168.60.1`, NX 侧 `192.168.60.2`; 仓库路径 PC 侧 `~/Documents/TurtleBot3_TX2NX_ws`, NX 侧 `~/TurtleBot3_TX2NX_ws`.

## M1.0 步骤与产物

M1 产物为 Jazzy 容器镜像, NX 上的 TensorRT 8.2 engine, 以及容器内 GPU 访问与 ROS 2 通信环境. 按下表顺序执行, 后一步依赖前一步的产物:

| 步骤 | 内容 | 产物或状态 |
| --- | --- | --- |
| M1.1 | 材料与事先准备 | 硬件, 账号, ONNX 模型与代理就绪 |
| M1.2 | PC 与 NX 网络直连 | `192.168.60.1/24` 与 `192.168.60.2/24`, SSH, iperf3 |
| M1.3 | NX 存储, Docker, NVIDIA runtime, TensorRT, 代理 | NVMe 挂载与 swap, `nvidia` runtime, 宿主 TensorRT 库与挂载清单 |
| M1.4 | PC 环境与工作区同步 | PC 可编译 `minimal_test`, NX 有源码与 ONNX 模型 |
| M1.5 | 镜像与 engine 构建 | `jazzy_minimal:arm64`, `cuda_test`, `models/yolov8n.engine` |
| M1.6 | 验证, 归档与临时镜像清理 | 按 `revalidation.md` 第 5 节完成, M1 完成 |

## M1.1 开始前准备

### M1.1.1 材料

| 编号   | 材料              | 规格或说明                                                                                | 数量 | 用途                                   |
| ------ | ----------------- | ----------------------------------------------------------------------------------------- | ---- | -------------------------------------- |
| M1-H01 | PC                | Ubuntu 24.04 amd64, 有线网卡 `enp8s0`, 无线网卡 `wlp14s0`, ROS 2 Jazzy, `uv`, Clash Verge | 1    | 编码, 训练, 同步与代理出口             |
| M1-H02 | NX                | Jetson TX2 NX, JetPack 4.6.6, Ubuntu 18.04 aarch64, 4GB 内存, 原装电源适配器              | 1    | 原生编译与推理                         |
| M1-H03 | 外接 NVMe SSD     | 安装于 NX, 用于 Docker 数据目录与 swap                                                    | 1    | 镜像与数据存储                         |
| M1-H04 | 千兆以太网线      | 连接 PC `enp8s0` 与 NX `eth0`                                                             | 1    | 点对点直连, `rsync` 与代理链路         |
| M1-H05 | 本地操作外设      | NX 显示, 键盘, 鼠标; 或可用的现有 SSH 通道                                                | 1 套 | 首次配置 NX 与排查网络                 |
| M1-H06 | NGC 账号          | 可用的 API Key                                                                            | 1    | 拉取 `nvcr.io/nvidia/l4t-base:r32.7.1` |
| M1-H07 | YOLOv8n ONNX 模型 | PC 侧 `models/yolov8n.onnx`, 或由 `scripts/export_onnx.py` 导出                           | 1    | TensorRT engine 转换与推理验证         |

M1 只涉及 PC, NX, 外接 NVMe 与以太网连接, 不涉及其他硬件.

### M1.1.2 事先准备

1. 接线前关闭 PC 与 NX 电源, 将 M1-H03 NVMe 安装到 NX, 用 M1-H04 以太网线连接 PC 的 `enp8s0` 与 NX 的 `eth0`; 确认连接方向与网口标识.
2. 确认 NVMe 中没有需要保留的数据; M1.3 的 `parted mklabel` 会清空分区表.
3. 启动 PC, 登录后先启动 Clash Verge, 开启 Allow LAN, 使代理监听 `0.0.0.0:7897`, 保持 Wi-Fi 联网用于访问外网; 然后打开终端模拟器执行后续命令. 代理必须先于终端模拟器启动.
4. 启动 NX, 接入原装电源, 登录 Ubuntu 18.04; 若 SSH 尚未启用, 先用本地外设完成 M1.2 的 SSH 配置; 用 `ip -br link` 确认网口为 `eth0`.
5. 确认 PC 侧 `models/yolov8n.onnx` 存在; 若不存在, 在 PC 的 `uv` Python 环境执行 `python scripts/export_onnx.py`.
6. 记录 PC 与 NX 当前状态; 后续凡是设备, 接线或阶段切换, 均在对应小节开头重新确认准备条件.

### M1.1.3 执行约定

1. PC 侧构建命令在 `~/Documents/TurtleBot3_TX2NX_ws` 执行; NX 侧命令在 `~/TurtleBot3_TX2NX_ws` 执行.
2. 首次部署按 M1.2 至 M1.5 顺序执行一次; 部署完成后按 `revalidation.md` 执行全部验证并归档日志.
3. 重复验证不得执行本阶段的分区, 格式化, 数据目录迁移与软件包重装命令; 需要的非破坏性前置恢复命令已列在 `revalidation.md`.

## M1.2 网络直连

准备: 已按 M1.1.2 完成以太网线连接; PC 的 `enp8s0` 与 NX 的 `eth0` 已识别; PC 侧 Clash Verge 已先于终端模拟器启动; 以下配置在 PC 与 NX 本地终端分别执行.

<a id="m1-2-1"></a>

### M1.2.1 配置

PC 端使用板载网卡 `enp8s0`, Wi-Fi (`wlp14s0`) 保持用于上网与代理:

```bash
sudo ip addr replace 192.168.60.1/24 dev enp8s0
sudo ip link set enp8s0 up
```

NX 端 (网口名以 `ip -br link` 为准, TX2 NX 上为 `eth0`):

```bash
sudo ip addr replace 192.168.60.2/24 dev eth0
sudo ip link set eth0 up
```

静态地址使用 `ip addr replace`, 重复执行不会叠加地址. 本节配置完成后, 网络验证按 `revalidation.md` 的 M1.2 执行.

NX 端启用 SSH:

```bash
sudo apt-get install -y openssh-server ethtool
sudo systemctl enable --now ssh
```

PC 端安装网络测试工具:

```bash
sudo apt-get install -y iperf3 ethtool
```

NX 端安装带宽测试工具:

```bash
sudo apt-get install -y iperf3
```

## M1.3 NX 系统与容器运行时

准备: M1.2 已完成; NX 本地终端可用; NVMe 无有用数据; PC 的 Clash Verge 已开启 Allow LAN; 已准备 NGC API Key; 以下配置除特别说明外均在 NX 执行.

<a id="m1-3-1"></a>

### M1.3.1 磁盘与 Swap

`parted mklabel` 与 `mkfs.ext4` 会清空 `/dev/nvme0n1` 分区表与数据; 若该盘已挂载并正在使用, 跳过 M1.3.1:

```bash
lsblk
sudo parted /dev/nvme0n1 print
```

创建分区并格式化:

```bash
sudo parted /dev/nvme0n1 mklabel gpt
sudo parted /dev/nvme0n1 mkpart primary ext4 0% 100%
sudo partprobe /dev/nvme0n1
sudo mkfs.ext4 /dev/nvme0n1p1
```

挂载:

```bash
sudo mkdir -p /mnt/nvme0n1p1
sudo blkid /dev/nvme0n1p1
```

在 `/etc/fstab` 追加 (`<uuid>` 替换为 `blkid` 输出):

```text
UUID=<uuid> /mnt/nvme0n1p1 ext4 defaults 0 2
```

```bash
sudo mount -a
df -h /mnt/nvme0n1p1
```

Swap:

```bash
sudo fallocate -l 16G /mnt/nvme0n1p1/16GB.swap
sudo chmod 600 /mnt/nvme0n1p1/16GB.swap
sudo mkswap /mnt/nvme0n1p1/16GB.swap
sudo swapon /mnt/nvme0n1p1/16GB.swap
```

在 `/etc/fstab` 追加:

```text
/mnt/nvme0n1p1/16GB.swap none swap sw 0 0
```

<a id="m1-3-2"></a>

### M1.3.2 Docker 与 NVIDIA Runtime

探测现状:

```bash
dpkg -l | grep -iE 'nvidia-docker|nvidia-container|libnvidia-container'
docker info 2>/dev/null | grep -i runtime
```

若 runtime 缺失, 安装:

```bash
sudo apt-get update
sudo apt-get install -y docker.io
sudo systemctl enable --now docker
sudo apt-get install -y nvidia-docker2
```

不使用 `nvidia-ctk`: 该命令要求 NVIDIA Container Toolkit 1.7.0 以上, JetPack 4.6 源中不保证存在. 直接维护 `daemon.json`:

```json
{
  "runtimes": {
    "nvidia": {
      "path": "nvidia-container-runtime",
      "runtimeArgs": []
    }
  },
  "default-runtime": "nvidia"
}
```

```bash
sudo systemctl restart docker
sudo docker info | grep -iE 'Default Runtime|Runtimes'
sudo usermod -aG docker $USER
```

容器镜像声明 GPU 可见性; 不声明时 NVIDIA runtime 默认不挂载设备与库, NGC 的 l4t 镜像内置这些变量:

```dockerfile
ENV NVIDIA_VISIBLE_DEVICES=all
ENV NVIDIA_DRIVER_CAPABILITIES=all
```

<a id="m1-3-3"></a>

### M1.3.3 TensorRT 8.2

JetPack 4.6 的 TensorRT 不必然随系统自带, 先确认:

```bash
dpkg -l | grep -i tensorrt
ls /usr/lib/aarch64-linux-gnu/ | grep -i nvinfer
```

若均无输出, 安装:

```bash
sudo apt-get update
sudo apt-get install -y nvidia-tensorrt
```

若 apt 源无该包, 用 SDK Manager 在已有系统上仅勾选 TensorRT 组件补装.

官方 runtime 挂载清单不含 TensorRT, 需把库加入 `/etc/nvidia-container-runtime/host-files-for-container.d/l4t.csv`:

```text
lib, /usr/lib/aarch64-linux-gnu/libnvinfer.so.8.2.1
lib, /usr/lib/aarch64-linux-gnu/libnvinfer_plugin.so.8.2.1
lib, /usr/lib/aarch64-linux-gnu/libnvonnxparser.so.8.2.1
lib, /usr/lib/aarch64-linux-gnu/libnvparsers.so.8.2.1
lib, /usr/lib/aarch64-linux-gnu/libEGL.so.1
lib, /usr/lib/aarch64-linux-gnu/libGLdispatch.so.0
```

条目格式为 `类型, 路径`. 后两行是 `libnvinfer` 的图形栈依赖, 其中 NvMedia 与 DLA 由官方清单的 `tegra/` 条目提供, GLVND 的 `libEGL` 需补充. 修改后重启 `dockerd`:

```bash
sudo systemctl restart docker
```

<a id="m1-3-4"></a>

### M1.3.4 数据目录迁移

在拉取大量镜像前迁移. 停止服务后复制:

```bash
sudo systemctl stop docker docker.socket containerd
sudo mkdir -p /mnt/nvme0n1p1/docker
sudo rsync -aHAX /var/lib/docker/ /mnt/nvme0n1p1/docker/
```

`daemon.json` 追加 `data-root`:

```json
{
  "runtimes": {
    "nvidia": {
      "path": "nvidia-container-runtime",
      "runtimeArgs": []
    }
  },
  "default-runtime": "nvidia",
  "data-root": "/mnt/nvme0n1p1/docker"
}
```

```bash
sudo systemctl start docker
```

```bash
sudo rm -rf /var/lib/docker
```

<a id="m1-3-5"></a>

### M1.3.5 代理

NX 不安装 Clash Verge Rev (arm64 构建已被上游移除, 且其要求 Ubuntu 20.04 以上). NX 复用 PC 的 Clash 代理, 地址取 PC 直连网卡 IP `192.168.60.1`, 因为代理流量经直连链路到达 PC, 再由 PC 的 Wi-Fi 出口访问外网. 不要填 PC 的 Wi-Fi IP, NX 经直连链路访问不到该网段.

代理分两类, 读取位置不同:

| 操作                                               | 读取代理的位置                                              |
| -------------------------------------------------- | ----------------------------------------------------------- |
| `docker login`, `docker manifest`, `docker buildx` | CLI 进程的环境变量, 或 `~/.docker/config.json` 的 `proxies` |
| `docker pull`, `docker run` 拉取镜像               | `dockerd` 的 systemd drop-in                                |

Go 解析代理时大写优先, 四个变量都应设置. 让 `dockerd` 长期走代理:

```bash
sudo mkdir -p /etc/systemd/system/docker.service.d
sudo tee /etc/systemd/system/docker.service.d/proxy.conf > /dev/null <<'EOF'
[Service]
Environment="HTTP_PROXY=http://192.168.60.1:7897"
Environment="HTTPS_PROXY=http://192.168.60.1:7897"
Environment="NO_PROXY=localhost,127.0.0.1,::1"
EOF
```

```bash
sudo systemctl daemon-reload
sudo systemctl restart docker
```

`daemon-reload` 与 `restart` 缺一不可. 代理为手动启动, 构建前须确认 PC 上 Clash 已开启.

本节配置完成后, 宿主系统, 存储, Docker runtime, TensorRT 与代理验证按 `revalidation.md` 的 M1.3 执行.

## M1.4 PC 环境与工作区同步

准备: M1.2 与 M1.3 已完成; NX 的 SSH 服务与直连链路可用; PC 侧 ROS 2 Jazzy 已安装于 `/opt/ros/jazzy`; PC 不安装 Docker; 以下配置在 PC 执行.

<a id="m1-4-1"></a>

### M1.4.1 PC 环境与同步

1. 编码: VSCode 加本地 ROS 2 Jazzy (`/opt/ros/jazzy`); 在 C/C++ 配置中把 `/opt/ros/jazzy/include/**` 加入 `includePath`.
2. 训练: `uv` 管理的 Python 3.12 环境, 含 PyTorch cu128 与 Ultralytics.
3. 不使用 VSCode Remote-SSH: 它会在 NX 上运行 VSCode Server, 占用 NX 资源, 且把代码真源迁到 NX.

工作区结构:

```text
TurtleBot3_TX2NX_ws/
├── docs/
│   ├── index.md
│   ├── design.md
│   ├── troubleshooting.md
│   ├── references.md
│   ├── M1/
│   │   ├── reproduction.md
│   │   ├── revalidation.md
│   │   └── experiments.md
│   ├── M2/
│   │   ├── reproduction.md
│   │   └── experiments.md
│   ├── M3/
│   │   ├── reproduction.md
│   │   └── experiments.md
│   ├── M4/
│   │   └── reproduction.md
│   ├── M5/
│   │   └── reproduction.md
│   ├── M6/
│   │   └── reproduction.md
│   ├── M7/
│   │   └── reproduction.md
│   ├── M8/
│   │   └── reproduction.md
│   └── M9/
│       └── reproduction.md
├── docker/
│   ├── jazzy_minimal/
│   │   ├── Dockerfile
│   │   └── entrypoint.sh
│   └── cuda_test/
│       ├── Dockerfile
│       └── deviceQuery.cu
├── experiments/
│   ├── logs/M1/
│   ├── logs/M2/
│   ├── logs/M3/
│   └── run/
├── models/
│   └── yolov8n.onnx
├── scripts/
│   ├── capture_m2_visual.py
│   ├── capture_m3_visual.py
│   ├── export_onnx.py
│   └── trt_link_check.cpp
└── src/
    ├── minimal_test/
    └── semantic_detector/
```

PC 工作区包含全部源码与 M1 至 M3 文档; `experiments/logs/` 只保存在 PC; `models/yolov8n.engine` 只在 NX 生成. 源码, 脚本与构建产物的对应关系如下:

| 路径 | 作用 | 所属阶段 |
| --- | --- | --- |
| `docker/jazzy_minimal/Dockerfile` | 基于 `ros:jazzy-ros-base` 安装传感器驱动与 `vision_msgs`, 设置 GPU/cyclonedds 环境变量, 编译 `minimal_test` 并忽略 `semantic_detector` | M1 构建, M2 与 M3 复用 |
| `docker/jazzy_minimal/entrypoint.sh` | 加载 ROS 2 与工作区环境, 补充 Tegra 库路径后执行命令 | M1 |
| `docker/cuda_test/Dockerfile`, `docker/cuda_test/deviceQuery.cu` | 基于 `nvcr.io/nvidia/l4t-base:r32.7.1`, 编译并运行 CUDA 设备查询 | M1 |
| `scripts/trt_link_check.cpp` | 创建 TensorRT runtime 并打印库版本, 验证容器内编译链接 | M1 |
| `scripts/export_onnx.py` | 将 YOLOv8n 导出为 640x640, opset 12 的 ONNX | M1 资产准备 |
| `src/minimal_test/` | 10 Hz 字符串发布者与订阅者 | M1 通信验证 |
| `src/semantic_detector/` | 需要宿主机 TensorRT 头文件, 镜像构建时忽略, M3 在容器内挂载后编译 | M3 |
| `scripts/capture_m2_visual.py`, `scripts/capture_m3_visual.py` | M2 传感器样本与 M3 标注样本采集 | M2, M3 |

PC 本地编译验证 (构建型):

```bash
cd ~/Documents/TurtleBot3_TX2NX_ws
source /opt/ros/jazzy/setup.sh
colcon build --packages-select minimal_test
```

NX 上创建同名工作区:

```bash
mkdir -p ~/TurtleBot3_TX2NX_ws
```

PC 工作区根推送 (不使用通配符排除 engine, 故障记录见 `../troubleshooting.md` 第 4 节):

```bash
rsync -avz --delete -e ssh \
  --exclude 'build' --exclude 'install' --exclude 'log' \
  --exclude 'experiments/run' --exclude 'experiments/logs' \
  --exclude 'models' \
  ./ changli@192.168.60.2:~/TurtleBot3_TX2NX_ws/

ssh changli@192.168.60.2 'mkdir -p ~/TurtleBot3_TX2NX_ws/models'
rsync -avz -e ssh models/ \
  changli@192.168.60.2:~/TurtleBot3_TX2NX_ws/models/
```

`--delete` 使 NX 副本与 PC 源一一对应. 排除 `build`, `install`, `log` 三类生成物, `experiments/run` 与 `experiments/logs`, 以及整个 `models` 目录:

1. `models` 目录整体排除, 不使用通配符排除 engine; 该目录由 NX 本地管理, engine 不会被 `--delete` 删除.
2. `models/` 目录用独立命令单独同步且不带 `--delete`, 同步 ONNX 等 PC 侧模型资产, NX 上已有的 engine 因无 `--delete` 不会被删除.
3. `experiments/run` 为各端临时输出, 不能被 PC 同步覆盖或删除.
4. 归档日志只保存在 PC 的 `experiments/logs/M1/`, 不同步到 NX, 也不在 NX 上建立第二份归档.

本节配置与同步完成后, PC 环境与同步验证按 `revalidation.md` 的 M1.4 执行.

## M1.5 镜像与 engine 构建

准备: M1.2 至 M1.4 已完成, NX 上已有 `models/yolov8n.onnx`; PC 的 Clash Verge 已启动; NGC API Key 可用; NX 磁盘空间充足; NX 的 Docker 数据目录位于 NVMe; 以下构建在 NX 执行. `docker build` 会重建同名镜像, `trtexec --saveEngine` 会覆盖同名 engine, 仅在产物缺失或确认重建时执行.

<a id="m1-5-1"></a>

### M1.5.1 镜像与 engine 构建

NX 登录 NGC (用户名固定 `$oauthtoken`, 密码为账号设置中生成的 API Key):

```bash
echo '<NGC_API_KEY>' | docker login nvcr.io -u '$oauthtoken' --password-stdin
docker pull nvcr.io/nvidia/l4t-base:r32.7.1
```

构建 Jazzy 镜像与 CUDA 测试镜像, 均在 NX 原生构建 (不带 `--platform`, 结果即 arm64); 镜像只在 NX 本地构建与使用, 不推送到 registry. 若 NX 经 PC Clash 代理访问公网软件源, 使用下列代理 build-arg 构建; 若 NX 可直接访问软件源, 可省略全部 `--build-arg`:

```bash
cd ~/TurtleBot3_TX2NX_ws
docker build \
  --build-arg HTTP_PROXY=http://192.168.60.1:7897 \
  --build-arg HTTPS_PROXY=http://192.168.60.1:7897 \
  --build-arg http_proxy=http://192.168.60.1:7897 \
  --build-arg https_proxy=http://192.168.60.1:7897 \
  --build-arg NO_PROXY=localhost,127.0.0.1,::1 \
  -t jazzy_minimal:arm64 -f docker/jazzy_minimal/Dockerfile .
docker build \
  --build-arg HTTP_PROXY=http://192.168.60.1:7897 \
  --build-arg HTTPS_PROXY=http://192.168.60.1:7897 \
  --build-arg http_proxy=http://192.168.60.1:7897 \
  --build-arg https_proxy=http://192.168.60.1:7897 \
  --build-arg NO_PROXY=localhost,127.0.0.1,::1 \
  -f docker/cuda_test/Dockerfile -t cuda_test .
```

开发迭代用挂载源码在容器内 `colcon build`, 不把源码与中间产物写入镜像; 仅在生成正式镜像时执行 `docker build`.

NX 宿主上转换 ONNX 为 TensorRT engine (耗时约 10 分钟, 属正常):

```bash
cd ~/TurtleBot3_TX2NX_ws
/usr/src/tensorrt/bin/trtexec --onnx=models/yolov8n.onnx --saveEngine=models/yolov8n.engine --fp16
```

本节构建完成后, 镜像产物, 容器环境, TensorRT 链接, Jazzy 通信, CUDA 直通与 engine 推理验证按 `revalidation.md` 的 M1.5 执行.

## M1.6 验证与收尾

按 `revalidation.md` 执行全部验证, 将日志归档到 PC 的 `experiments/logs/M1/`, 更新 `experiments.md`, 再按 `revalidation.md` 第 5.2 节清理 `cuda_test` 与 `nvcr.io/nvidia/l4t-base:r32.7.1` 等临时镜像. 完成后 M1 完成. 任一验证失败时按 `../troubleshooting.md` 记录并修复, 修复后从失败验证项重新执行.
