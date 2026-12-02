# 复现与构建

本文是命令的唯一来源, 按依赖顺序列出环境搭建, 镜像构建与实验步骤. 设计依据见 `design.md`, 实测数值见 `experiments.md`, 故障处理见 `troubleshooting.md`.

约定: PC 与 NX 的登录用户名均为 `changli`; 直连网段为 `192.168.60.0/24`, PC 侧 `192.168.60.1`, NX 侧 `192.168.60.2`.

## 1. 网络直连

### 1.1 静态 IP

PC 端使用板载网卡 `enp8s0`, Wi-Fi (`wlp14s0`) 保持用于上网与代理:

```bash
sudo ip addr add 192.168.60.1/24 dev enp8s0
sudo ip link set enp8s0 up
```

NX 端 (网口名以 `ip -br link` 为准, TX2 NX 上为 `eth0`):

```bash
sudo ip addr add 192.168.60.2/24 dev eth0
sudo ip link set eth0 up
```

在 PC 上验证:

```bash
ping -c 3 192.168.60.2
```

### 1.2 带宽验证

NX 上启动服务端:

```bash
sudo apt-get install -y iperf3
iperf3 -s
```

PC 上:

```bash
sudo apt-get install -y iperf3
iperf3 -c 192.168.60.2
```

### 1.3 代理

NX 不安装 Clash Verge Rev (arm64 构建已被上游移除, 且其要求 Ubuntu 20.04 以上). NX 复用 PC 的 Clash 代理, 地址取 PC 直连网卡 IP `192.168.60.1`, 因为代理流量经直连链路到达 PC, 再由 PC 的 Wi-Fi 出口访问外网. 不要填 PC 的 Wi-Fi IP, NX 经直连链路访问不到该网段.

在 PC 的 Clash Verge 中开启 Allow LAN, 使代理监听 `0.0.0.0:7897`.

代理分两类, 读取位置不同:

| 操作 | 读取代理的位置 |
| --- | --- |
| `docker login`, `docker manifest`, `docker buildx` | CLI 进程的环境变量, 或 `~/.docker/config.json` 的 `proxies` |
| `docker pull`, `docker run` 拉取镜像 | `dockerd` 的 systemd drop-in |

Go 解析代理时大写优先, 四个变量都应设置. NX 上临时验证:

```bash
export HTTP_PROXY=http://192.168.60.1:7897
export HTTPS_PROXY=http://192.168.60.1:7897
export http_proxy=http://192.168.60.1:7897
export https_proxy=http://192.168.60.1:7897
export NO_PROXY=localhost,127.0.0.1,::1
curl -sI https://registry-1.docker.io/v2/ | head -1
```

让 `dockerd` 长期走代理:

```bash
sudo mkdir -p /etc/systemd/system/docker.service.d
sudo tee /etc/systemd/system/docker.service.d/proxy.conf > /dev/null <<'EOF'
[Service]
Environment="HTTP_PROXY=http://192.168.60.1:7897"
Environment="HTTPS_PROXY=http://192.168.60.1:7897"
Environment="NO_PROXY=localhost,127.0.0.1,::1"
EOF
sudo systemctl daemon-reload
sudo systemctl restart docker
sudo docker info | grep -i proxy
```

`daemon-reload` 与 `restart` 缺一不可. 代理为手动启动, 构建前须确认 PC 上 Clash 已开启.

## 2. NX 系统配置

### 2.1 磁盘与 Swap

先确认磁盘无有用数据, `mklabel` 会清空分区表:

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

`/etc/fstab` 追加:

```text
/mnt/nvme0n1p1/16GB.swap none swap sw 0 0
```

### 2.2 TensorRT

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

条目格式为 `类型, 路径`. 后两行是 `libnvinfer` 的图形栈依赖, 其中 NvMedia 与 DLA 由官方清单的 `tegra/` 条目提供, GLVND 的 `libEGL` 需补充. 修改后重启 `dockerd`.

### 2.3 Docker 与 NVIDIA Runtime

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

容器镜像还需声明 GPU 可见性, 否则 runtime 不挂载设备与库. NGC 的 l4t 镜像内置这些变量, 普通镜像没有. 本工作区在 Dockerfile 中设置:

```dockerfile
ENV NVIDIA_VISIBLE_DEVICES=all
ENV NVIDIA_DRIVER_CAPABILITIES=all
```

### 2.4 数据目录迁移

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
sudo docker info | grep 'Docker Root Dir'
sudo rm -rf /var/lib/docker
```

## 3. PC 环境

PC 承担编码与训练, 不安装 Docker.

1. 编码: VSCode 加本地 ROS 2 Jazzy (`/opt/ros/jazzy`); 在 C/C++ 配置中把 `/opt/ros/jazzy/include/**` 加入 `includePath`.
2. 训练: `uv` 管理的 Python 3.12 环境, 含 PyTorch cu128 与 Ultralytics.
3. 不使用 VSCode Remote-SSH: 它会在 NX 上运行 VSCode Server, 占用 NX 资源, 且把代码真源迁到 NX.

工作区结构:

```text
TurtleBot3_TX2NX_ws/
├── docs/
│   ├── index.md
│   ├── design.md
│   ├── reproduction.md
│   ├── experiments.md
│   ├── troubleshooting.md
│   └── references.md
├── docker/
│   ├── jazzy_minimal/
│   │   ├── Dockerfile
│   │   └── entrypoint.sh
│   └── cuda_test/
│       ├── Dockerfile
│       └── deviceQuery.cu
├── experiments/
│   └── logs/
├── models/
├── scripts/
│   ├── export_onnx.py
│   ├── trt_link_check.cpp
│   ├── setup_nvme.sh
│   ├── setup_docker_nx.sh
│   └── sync_to_nx.sh
└── src/
    └── minimal_test/
```

## 4. 同步与构建

### 4.1 rsync 同步

NX 端启用 SSH:

```bash
sudo apt-get install -y openssh-server
sudo systemctl enable --now ssh
```

NX 上创建同名工作区:

```bash
mkdir -p ~/TurtleBot3_TX2NX_ws
```

PC 工作区根推送:

```bash
rsync -avz --delete -e ssh \
  --exclude 'build' --exclude 'install' --exclude 'log' --exclude 'models/*.engine' \
  ./ changli@192.168.60.2:~/TurtleBot3_TX2NX_ws/
```

`--delete` 使 NX 副本与 PC 源一一对应. 排除 `build`, `install`, `log` 三类生成物与 `models/*.engine`: engine 由 NX 的 `trtexec` 生成, PC 侧没有, 若参与 `--delete` 会被删除.

### 4.2 镜像构建

在 NX 上原生构建 (不带 `--platform`, 结果即 arm64):

```bash
cd ~/TurtleBot3_TX2NX_ws
docker build -t jazzy_minimal:arm64 -f docker/jazzy_minimal/Dockerfile .
```

### 4.3 开发迭代

代码改动后不重建镜像, 挂载源码在容器内编译:

```bash
# PC 同步
rsync -avz --delete -e ssh \
  --exclude 'build' --exclude 'install' --exclude 'log' --exclude 'models/*.engine' \
  ./ changli@192.168.60.2:~/TurtleBot3_TX2NX_ws/

# NX 编译
docker run --rm -it \
  -v ~/TurtleBot3_TX2NX_ws/src:/ros2_ws/src \
  -v ~/TurtleBot3_TX2NX_ws/build:/ros2_ws/build \
  -v ~/TurtleBot3_TX2NX_ws/install:/ros2_ws/install \
  jazzy_minimal:arm64 \
  bash -c 'colcon build'
```

## 5. 实验

### 5.1 实验一: Jazzy 节点通信

PC 本地编译验证:

```bash
cd ~/Documents/TurtleBot3_TX2NX_ws
source /opt/ros/jazzy/setup.bash
colcon build --packages-select minimal_test
source install/setup.bash
```

同步并构建后, NX 上运行:

```bash
docker run --network host -it --name jazzy_test jazzy_minimal:arm64
ros2 launch minimal_test minimal_test.launch.py
```

另开终端:

```bash
docker exec -it jazzy_test bash
source /opt/ros/jazzy/setup.bash
ros2 topic list
ros2 topic echo /topic
```

镜像定义见 `docker/jazzy_minimal/Dockerfile`; 节点定义见 `src/minimal_test/`.

### 5.2 实验二: CUDA 直通

登录 NGC (用户名固定 `$oauthtoken`, 密码为账号设置中生成的 API Key):

```bash
echo '<NGC_API_KEY>' | docker login nvcr.io -u '$oauthtoken' --password-stdin
docker pull nvcr.io/nvidia/l4t-base:r32.7.1
```

构建并运行:

```bash
cd ~/TurtleBot3_TX2NX_ws
docker build -f docker/cuda_test/Dockerfile -t cuda_test .
docker run --rm cuda_test sh -c 'nvcc -o deviceQuery deviceQuery.cu && ./deviceQuery'
```

### 5.3 实验三: TensorRT 与 YOLO

PC 导出 ONNX:

```bash
python scripts/export_onnx.py
```

同步后, NX 上挂载模型, 自检程序与头文件进入容器:

```bash
cd ~/TurtleBot3_TX2NX_ws
docker run --network host -it \
  -v ~/TurtleBot3_TX2NX_ws/models:/work \
  -v ~/TurtleBot3_TX2NX_ws/scripts:/src \
  -v /usr/include/aarch64-linux-gnu:/opt/host-include:ro \
  -v /usr/local/cuda-10.2/include:/opt/cuda-include:ro \
  jazzy_minimal:arm64
```

容器内确认库并编译链接:

```bash
ldconfig -p | grep -i nvinfer

g++ -o /tmp/trt_link_check /src/trt_link_check.cpp \
  -idirafter /opt/host-include -idirafter /opt/cuda-include \
  -L/usr/lib/aarch64-linux-gnu/tegra \
  -Wl,-rpath-link,/usr/lib/aarch64-linux-gnu/tegra \
  -Wl,--allow-shlib-undefined \
  -l:libnvinfer.so.8

LD_LIBRARY_PATH=/usr/lib/aarch64-linux-gnu/tegra /tmp/trt_link_check
```

宿主上转换与推理:

```bash
cd ~/TurtleBot3_TX2NX_ws
/usr/src/tensorrt/bin/trtexec --onnx=models/yolov8n.onnx --saveEngine=models/yolov8n.engine --fp16
/usr/src/tensorrt/bin/trtexec --loadEngine=models/yolov8n.engine --iterations=10 --avgRuns=10
```

ONNX 转 engine 在 TX2 NX 上耗时约 10 分钟, 属正常.

## 6. 执行顺序

```text
PC 与 NX 直连链路配置
  -> NX 磁盘配置
  -> NX TensorRT 与 runtime
  -> NX 数据目录迁移
  -> NX 网络代理
  -> PC rsync 同步
  -> 实验一 Jazzy 通信
  -> 实验二 CUDA 直通
  -> 实验三 TensorRT 与 YOLO
```

实验一验证用户态与内核兼容, 实验二验证 GPU 直通, 实验三在两者之上验证 TensorRT 与工具链共存. 任一前置失败则后续实验无意义.
