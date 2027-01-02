# M1 环境与工具链基线: 重复验证

适用于已完成 M1 首次部署的 PC 与 NX. 不执行 `reproduction.md` 中的分区, 格式化, 删除 Docker 数据目录或重装软件包命令. 前置配置或产物缺失时, 先按 `reproduction.md` 对应小节补齐, 再按对应条目重新验证.

## 1. 前置恢复与网络验证

### 1.1 启动代理

PC 先启动 Clash Verge, 开启 Allow LAN 并确认监听 `0.0.0.0:7897`, Wi-Fi 保持联网; 再在 PC 与 NX 打开终端.

### 1.2 恢复 PC 链路

PC 执行:

```bash
sudo ip addr replace 192.168.60.1/24 dev enp8s0
sudo ip link set enp8s0 up
```

### 1.3 恢复 NX 链路与 SSH

NX 本地终端执行:

```bash
sudo ip addr replace 192.168.60.2/24 dev eth0
sudo ip link set eth0 up
sudo systemctl start ssh
```

PC 执行 `ssh changli@192.168.60.2 true` 确认 SSH 可登录; 未配置免密时按提示输入密码. NX 上 Docker 未运行时执行 `sudo systemctl start docker`.

### 1.4 校正时钟

链路和 SSH 已验证可用后执行; 校时必须在定义 NX 日期变量与生成日志之前完成. PC 时区为 `Asia/Shanghai`; NX 的 NTP 不经过 HTTP 代理, 由 PC 通过 SSH 写入当前时间. PC 执行:

```bash
PC_TIME=$(date '+%Y-%m-%d %H:%M:%S')
ssh -t changli@192.168.60.2 "
  sudo timedatectl set-timezone Asia/Shanghai
  sudo timedatectl set-ntp false || true
  sudo date -s '$PC_TIME'
  sudo hwclock -w || true
  date '+%Y-%m-%d %H:%M:%S %Z %z'
"
```

查看: 最后一行日期, 时间与时区 `CST +0800` 与 PC 一致. `timedatectl` 不可用时去掉前两行, 只保留 `date -s`, `hwclock -w` 与 `date`.

### 1.5 定义日志变量

校时后, PC 与 NX 各自在仓库根执行:

```bash
mkdir -p experiments/run
export M1_LOG_DIR=experiments/run
export M1_DATE=$(date +%F)
```

PC 另建归档目录:

```bash
mkdir -p experiments/logs/M1
```

后续命令中的 `M1_LOG_DIR` 与 `M1_DATE` 依赖本步, 换终端后需重新定义.

### 1.6 PC 链路与连通性

PC 执行:

```bash
set -o pipefail
{ ip -br addr show enp8s0; ethtool enp8s0 | grep -E 'Speed|Duplex'; ping -c 3 192.168.60.2; } 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-pc-network.log"
```

查看: `enp8s0` 为 `192.168.60.1/24`, 速率 `1000Mb/s`, `ping` 丢包率为 0. `ethtool` 的 netlink/WOL 权限提示不影响判读.

### 1.7 NX 链路

NX 本地终端执行:

```bash
set -o pipefail
{ ip -br addr show eth0; ethtool eth0 | grep -E 'Speed|Duplex'; } 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-nx-network.log"
```

查看: `eth0` 为 `192.168.60.2/24`, 速率 `1000Mb/s`. WOL 或 netlink 权限提示不影响判读.

### 1.8 带宽

NX 启动服务端:

```bash
set -o pipefail
timeout 30s iperf3 -s -1 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-nx-iperf-server.log"
```

PC 执行客户端:

```bash
set -o pipefail
iperf3 -c 192.168.60.2 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-pc-iperf.log"
```

查看: 客户端与服务端无报错, 发送与接收吞吐为 1 Gbps 量级.

### 1.9 同步工作区

校时后, PC 仓库根执行:

```bash
cd ~/Documents/TurtleBot3_TX2NX_ws
rsync -avz --delete -e ssh \
  --exclude 'build' --exclude 'install' --exclude 'log' \
  --exclude 'experiments/run' --exclude 'experiments/logs' \
  --exclude 'models' \
  ./ changli@192.168.60.2:~/TurtleBot3_TX2NX_ws/

ssh changli@192.168.60.2 'mkdir -p ~/TurtleBot3_TX2NX_ws/models'
rsync -avz -e ssh models/ \
  changli@192.168.60.2:~/TurtleBot3_TX2NX_ws/models/
```

排除 `models` 与两次同步的原因见 `../troubleshooting.md` 第 4 节. 不带 `--delete` 的 `models/` 同步不会删除 NX 上已有的 engine.

## 2. PC 环境与同步验证

### 2.1 ROS 2 与本地编译产物

PC 执行. `install/setup.bash` 不存在或 `minimal_test` 未编译时, 先执行构建命令, 再执行验证命令:

```bash
cd ~/Documents/TurtleBot3_TX2NX_ws
source /opt/ros/jazzy/setup.sh
colcon build --packages-select minimal_test
```

```bash
set -o pipefail
{ source /opt/ros/jazzy/setup.sh; source install/setup.sh; ros2 pkg prefix minimal_test; ros2 --help | head -n 3; } 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-pc-ros2.log"
```

查看: 退出码 0, `ros2 pkg prefix minimal_test` 输出工作区 `install/minimal_test` 路径.

### 2.2 同步完整性

PC 执行:

```bash
set -o pipefail
ssh changli@192.168.60.2 'cd ~/TurtleBot3_TX2NX_ws && ls docs/M1/reproduction.md docs/M1/revalidation.md docs/M1/experiments.md docker/jazzy_minimal/Dockerfile docker/cuda_test/Dockerfile src/minimal_test/package.xml models/yolov8n.onnx' 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-sync-check.log"
```

查看: 7 个文件全部存在, 退出码 0.

## 3. NX 系统与运行时验证

以下在 NX 仓库根执行. 构建对照见 `reproduction.md` 的 M1.3.

### 3.1 宿主系统

```bash
set -o pipefail
{ uname -a; cat /etc/os-release; } 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-nx-os.log"
```

查看: 内核 `4.9.337-tegra`, 发行版 Ubuntu 18.04, 架构 `aarch64`.

### 3.2 存储与 swap

```bash
set -o pipefail
{ lsblk; df -h /mnt/nvme0n1p1; swapon --show; free -h; } 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-nx-storage.log"
```

查看: NVMe 挂载于 `/mnt/nvme0n1p1`, 16G `/mnt/nvme0n1p1/16GB.swap` 已生效.

### 3.3 Docker 与 NVIDIA runtime

```bash
set -o pipefail
docker info 2>/dev/null | grep -iE 'Default Runtime|Runtimes|Docker Root Dir' 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-nx-docker.log"
```

查看: 默认 runtime 为 `nvidia`, Docker Root Dir 为 `/mnt/nvme0n1p1/docker`.

### 3.4 宿主 TensorRT 与挂载清单

```bash
set -o pipefail
{ ls -l /usr/lib/aarch64-linux-gnu/libnvinfer.so.8.2.1 /usr/lib/aarch64-linux-gnu/libnvinfer_plugin.so.8.2.1 /usr/lib/aarch64-linux-gnu/libnvonnxparser.so.8.2.1 /usr/lib/aarch64-linux-gnu/libnvparsers.so.8.2.1; grep -E 'libnvinfer|libnvonnxparser|libnvparsers|libEGL|libGLdispatch' /etc/nvidia-container-runtime/host-files-for-container.d/l4t.csv; } 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-nx-trt-host.log"
```

查看: 四个库文件存在, `l4t.csv` 含对应 `lib,` 条目.

### 3.5 代理连通性

NX 临时导出代理变量:

```bash
export HTTP_PROXY=http://192.168.60.1:7897
export HTTPS_PROXY=http://192.168.60.1:7897
export http_proxy=http://192.168.60.1:7897
export https_proxy=http://192.168.60.1:7897
export NO_PROXY=localhost,127.0.0.1,::1
```

```bash
set -o pipefail
{ docker info 2>/dev/null | grep -iE 'HTTP Proxy|HTTPS Proxy|No Proxy'; curl -sI https://registry-1.docker.io/v2/ | head -1; } 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-nx-proxy.log"
```

查看: `docker info` 显示代理, `curl` 返回 HTTP 响应头且无超时.

## 4. NX 镜像, 容器与 engine 验证

以下在 NX 执行. M1 验证需要 `jazzy_minimal:arm64`, `cuda_test` 与 `models/yolov8n.engine`. 上一次验证后已清理 `cuda_test` 或 `nvcr.io/nvidia/l4t-base:r32.7.1` 时, 先按 `reproduction.md` 的 M1.5.1 重建缺失镜像, 再执行本节.

### 4.1 产物检查

```bash
cd ~/TurtleBot3_TX2NX_ws
docker info >/dev/null 2>&1 && echo 'docker: OK' || echo 'docker: unavailable or permission denied'
for image in jazzy_minimal:arm64 cuda_test; do
  docker image inspect "$image" >/dev/null 2>&1 && echo "$image: OK" || echo "$image: MISSING"
done
test -s models/yolov8n.engine && echo 'models/yolov8n.engine: OK' || echo 'models/yolov8n.engine: MISSING or empty'
```

查看: 全部为 `OK`. 任一项非 `OK` 时停止, 按 `reproduction.md` 补齐后重跑本步.

### 4.2 镜像产物

```bash
set -o pipefail
docker image inspect jazzy_minimal:arm64 cuda_test --format '{{.RepoTags}} {{.Id}} {{.Architecture}}' 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-nx-images.log"
```

查看: 两个镜像架构均为 `arm64`, 记录镜像 ID.

### 4.3 容器环境

```bash
set -o pipefail
docker run -i --rm jazzy_minimal:arm64 bash <<'EOF' 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-container-os.log"
uname -r
cat /etc/os-release
g++ --version | head -n 1
EOF
```

查看: 内核 `4.9.337-tegra`, 发行版 Ubuntu 24.04, 记录 `g++` 版本.

### 4.4 容器内 TensorRT 库与链接

```bash
set -o pipefail
docker run -i --rm \
  -v ~/TurtleBot3_TX2NX_ws/scripts:/src \
  -v /usr/include/aarch64-linux-gnu:/opt/host-include:ro \
  -v /usr/local/cuda-10.2/include:/opt/cuda-include:ro \
  jazzy_minimal:arm64 bash <<'EOF' 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-container-trt-link.log"
    ldconfig -p | grep -i nvinfer
    g++ -o /tmp/trt_link_check /src/trt_link_check.cpp \
      -idirafter /opt/host-include -idirafter /opt/cuda-include \
      -L/usr/lib/aarch64-linux-gnu/tegra \
      -Wl,-rpath-link,/usr/lib/aarch64-linux-gnu/tegra \
      -Wl,--allow-shlib-undefined \
      -l:libnvinfer.so.8
    LD_LIBRARY_PATH=/usr/lib/aarch64-linux-gnu/tegra /tmp/trt_link_check
EOF
```

查看: `ldconfig` 列出 `libnvinfer`, 编译链接退出码 0, 输出 `TensorRT version: 8201`.

### 4.5 Jazzy 节点通信

```bash
set -o pipefail
docker run -i --rm --network host jazzy_minimal:arm64 bash <<'EOF' 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-ros2-comm.log"
  timeout 35s ros2 launch minimal_test minimal_test.launch.py > /tmp/m1-ros2-launch.log 2>&1 &
  launch_pid=$!
  sleep 3
  ros2 topic list
  timeout 5s ros2 topic echo /topic --once || true
  timeout 10s ros2 topic hz /topic || true
  wait "$launch_pid" || true
  cat /tmp/m1-ros2-launch.log
  grep -c "Received:" /tmp/m1-ros2-launch.log
EOF
```

查看: `/topic` 可见, `echo` 收到 `count:` 消息, 频率约 10 Hz, launch 日志时间跨度不少于 30 s, 订阅端接收计数不少于 285.

### 4.6 CUDA 直通

```bash
set -o pipefail
docker run -i --rm cuda_test sh <<'EOF' 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-cuda-devicequery.log"
nvcc --version
nvcc -o /tmp/deviceQuery deviceQuery.cu && /tmp/deviceQuery
EOF
```

查看: `nvcc` 可用, 设备数 1, 计算能力 6.2, 设备名为 NVIDIA Tegra X2 或同类 Tegra.

### 4.7 engine 文件与推理

```bash
set -o pipefail
{ ls -l models/yolov8n.onnx models/yolov8n.engine; sha256sum models/yolov8n.onnx models/yolov8n.engine; } 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-trt-engine-file.log"
```

```bash
set -o pipefail
/usr/src/tensorrt/bin/trtexec --loadEngine=models/yolov8n.engine --iterations=10 --avgRuns=10 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-trt-infer.log"
```

查看: ONNX 与 engine 非空并记录 SHA-256; `trtexec` 退出码 0, 日志含 GPU 计算耗时与吞吐, 记录推理帧率.

## 5. 归档, 清理与停止条件

任一验证不通过时停止, 按 `../troubleshooting.md` 记录并修复, 从失败项重新执行.

### 5.1 日志归档

PC 侧日志验证通过后复制到归档目录; M2 与 M3 的 PNG, CSV 样本使用同样命令, 目标目录改为 `experiments/logs/M2/` 或 `experiments/logs/M3/`; 先执行 `mkdir -p experiments/logs/M2 experiments/logs/M3` 建目录:

```bash
cd ~/Documents/TurtleBot3_TX2NX_ws
cp experiments/run/<文件名> experiments/logs/M1/
```

NX 侧日志由 PC 拉取后复制到归档目录:

```bash
cd ~/Documents/TurtleBot3_TX2NX_ws
rsync -avz -e ssh \
  --include '<文件名>' --exclude '*' \
  'changli@192.168.60.2:~/TurtleBot3_TX2NX_ws/experiments/run/' \
  experiments/run/
cp experiments/run/<文件名> experiments/logs/M1/
```

归档要求: 保持原文件名; 只归档通过且被 `experiments.md` 引用的文件; 同一结论只保留一份; `experiments/logs/M1/` 只放日志与样本. NX 的 `experiments/run/` 定期清空, 不把 PC 归档同步回 NX.

### 5.2 临时镜像清理

全部验证通过并完成日志归档后执行. 清理已停止容器, 悬空镜像与 M1 临时测试镜像, 保留 `jazzy_minimal:arm64` 与 `ros:jazzy-ros-base`:

```bash
docker container prune -f
docker image prune -f
docker rmi cuda_test 2>/dev/null || true
docker rmi nvcr.io/nvidia/l4t-base:r32.7.1 2>/dev/null || true
docker system df
```

不执行 `docker system prune -a` 或 `docker builder prune`, 避免删除当前镜像与构建缓存. 清理后再次执行 M1 验证时, 按 `reproduction.md` 的 M1.5.1 重建 `cuda_test` 所需镜像.
