# M1 环境与工具链基线: 重复验证

本文是 M1 全部验证型命令的唯一来源, 适用于已完成首次部署的 PC 与 NX, 也用于验证结果的重复核查. 首次部署与重建命令见同目录 `reproduction.md`; 该文件包含覆写型指令, 不得在重复验证中执行.

本文的命令只做状态恢复与核查, 不包含分区, 格式化, 删除 Docker 数据目录或重装软件包的操作. 若发现某个前置配置或构建产物缺失, 停止验证并按下文明确的指引回到 `reproduction.md` 对应小节处理, 不自行执行覆写型命令.

## 1. 运行前准备

准备顺序固定为: 启动代理, 恢复网络链路, 校正时钟, 同步工作区, 定义日志变量. 后续步骤依赖前一步.

### 1.1 启动代理并恢复网络链路

第一步先在 PC 上启动 Clash Verge, 开启 Allow LAN 并确认监听 `0.0.0.0:7897`, Wi-Fi 保持联网; 然后在 PC 与 NX 打开终端模拟器执行后续命令. 代理必须先于终端模拟器启动, 顺序不能反.

在 PC 上恢复直连网卡 (已存在地址时 `ip addr replace` 不会叠加地址):

```bash
sudo ip addr replace 192.168.60.1/24 dev enp8s0
sudo ip link set enp8s0 up
```

在 NX 本地终端恢复直连网卡与 SSH 服务:

```bash
sudo ip addr replace 192.168.60.2/24 dev eth0
sudo ip link set eth0 up
sudo systemctl start ssh
```

Clash 属于手动启动的应用, 不在命令行中自动拉起. 若后续验证发现 Docker 服务未运行, 只允许执行:

```bash
sudo systemctl start docker
```

不得在重复验证中执行 `reproduction.md` M1.3.4 的 Docker 数据目录迁移或 `rm -rf /var/lib/docker`. 网络恢复完成后, 网络的正式验证按第 2 节执行.

### 1.2 校正时钟

PC 时区为 `Asia/Shanghai` (CST, +0800). NX 经直连链路与 PC 的 HTTP 代理访问外网, NTP 的 UDP 123 不经过 HTTP 代理, 因此不使用联网校时, 由 PC 通过 SSH 把当前时间写入 NX. 在 PC 执行:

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

最后一行应输出与 PC 相同的日期, 时间与时区 `CST +0800`; 若 `timedatectl` 不可用, 可去掉前两行, 只保留 `sudo date -s`, `sudo hwclock -w` 与 `date` 检查.

### 1.3 同步 PC 与 NX 工作区

重复验证开始前, PC 与 NX 的目录可能已有较大差异, 必须在 PC 仓库根执行同步. 同步属于构建型操作, 不归档日志. 同步命令不使用通配符排除 engine, 因为 shell 可能提前展开未引用通配符, 且远程路径通配符不被远端 rsync 展开; 故障记录见 `../troubleshooting.md` 第 4 节.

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

排除项的含义:

1. `experiments/run` 是 PC 与 NX 各自的临时输出目录, 不能被同步覆盖或删除.
2. `experiments/logs` 是 PC 独有的归档目录, 不同步到 NX, 避免 NX 形成第二份归档或被 `--delete` 删除 PC 未同步的归档.
3. `models` 目录整体排除, 不依赖通配符排除 engine; engine 由 NX 本地生成与保存, 主同步的 `--delete` 不会触碰该目录.
4. `models/` 目录用独立的不带 `--delete` 命令同步, 同步 PC 侧模型资产; 不带 `--delete` 保证 NX 上已有的 engine 不会被删除, 也不硬编码具体模型文件名.

### 1.4 定义日志变量

以下变量在 PC 与 NX 各自用于后续验证命令, 两边都先执行. 若此前已经在同一终端执行过, 重新执行以确保日期变量存在:

```bash
mkdir -p experiments/run
export M1_LOG_DIR=experiments/run
export M1_DATE=$(date +%F)
```

归档目录只在 PC 上使用:

```bash
mkdir -p experiments/logs/M1
```

## 2. M1.2 网络验证

准备: 已完成第 1 节的网络恢复, 时钟校正, 同步与日志变量定义; PC 与 NX 各自处于仓库根目录. NX 侧命令在 NX 本地终端执行.

构建对照: 网卡配置, SSH 与工具安装见 [M1.2.1](reproduction.md#m1-2-1).

PC 端链路与连通性:

```bash
set -o pipefail
{ ip -br addr show enp8s0; ethtool enp8s0 | grep -E 'Speed|Duplex'; ping -c 3 192.168.60.2; } 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-pc-network.log"
```

判据: `enp8s0` 地址为 `192.168.60.1/24`, 协商速率为 `1000Mb/s`, `ping` 丢包率为 0. `ethtool` 可能附带 `netlink error: Operation not permitted` 或 WOL 查询权限提示, 该提示不影响 `Speed` 与 `Duplex` 的判读.

NX 端链路:

```bash
set -o pipefail
{ ip -br addr show eth0; ethtool eth0 | grep -E 'Speed|Duplex'; } 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-nx-network.log"
```

判据: `eth0` 地址为 `192.168.60.2/24`, 协商速率为 `1000Mb/s`. `ethtool` 可能附带 `Cannot get wake-on-lan settings: Operation not permitted` 或 `netlink error: Operation not permitted`, 该提示来自网卡驱动的 WOL 查询权限限制, 不影响地址与链路速率验证; 判据只检查 `Speed` 与 `Duplex` 两行及退出码.

带宽测试: 在 NX 终端启动服务端并记录日志:

```bash
set -o pipefail
timeout 30s iperf3 -s -1 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-nx-iperf-server.log"
```

在 PC 终端执行客户端并记录日志:

```bash
set -o pipefail
iperf3 -c 192.168.60.2 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-pc-iperf.log"
```

判据: 客户端与服务端无报错, 客户端记录发送与接收吞吐, 链路线速为 1 Gbps 量级.

## 3. M1.3 NX 系统与容器运行时验证

准备: 第 1 节完成; NX 本地终端可用; Docker 服务已确认运行 (`docker info` 可用则无需操作, 失败时只执行 `sudo systemctl start docker`); PC 的 Clash 已启动. 以下验证在 NX 执行.

构建对照: 存储 [M1.3.1](reproduction.md#m1-3-1), Docker [M1.3.2](reproduction.md#m1-3-2), TensorRT [M1.3.3](reproduction.md#m1-3-3), 数据目录 [M1.3.4](reproduction.md#m1-3-4), 代理 [M1.3.5](reproduction.md#m1-3-5).

NX 宿主系统:

```bash
set -o pipefail
{ uname -a; cat /etc/os-release; } 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-nx-os.log"
```

判据: 内核为 `4.9.337-tegra`, 发行版为 Ubuntu 18.04, 架构为 `aarch64`.

存储与 swap:

```bash
set -o pipefail
{ lsblk; df -h /mnt/nvme0n1p1; swapon --show; free -h; } 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-nx-storage.log"
```

判据: NVMe 分区挂载于 `/mnt/nvme0n1p1`, 16G swapfile `/mnt/nvme0n1p1/16GB.swap` 已生效.

Docker 与 NVIDIA runtime:

```bash
set -o pipefail
docker info 2>/dev/null | grep -iE 'Default Runtime|Runtimes|Docker Root Dir' 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-nx-docker.log"
```

判据: 默认 runtime 为 `nvidia`, Docker 数据根目录为 `/mnt/nvme0n1p1/docker`.

宿主 TensorRT 库与 runtime 挂载清单:

```bash
set -o pipefail
{ ls -l /usr/lib/aarch64-linux-gnu/libnvinfer.so.8.2.1 /usr/lib/aarch64-linux-gnu/libnvinfer_plugin.so.8.2.1 /usr/lib/aarch64-linux-gnu/libnvonnxparser.so.8.2.1 /usr/lib/aarch64-linux-gnu/libnvparsers.so.8.2.1; grep -E 'libnvinfer|libnvonnxparser|libnvparsers|libEGL|libGLdispatch' /etc/nvidia-container-runtime/host-files-for-container.d/l4t.csv; } 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-nx-trt-host.log"
```

判据: 四个库文件存在, `l4t.csv` 含对应 `lib,` 条目.

代理连通性 (在 NX 上临时导出代理变量后验证):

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

判据: `docker info` 显示代理配置, `curl` 返回 HTTP 响应头且无超时.

## 4. M1.4 PC 环境与同步验证

准备: 第 1 节已完成同步; PC 侧 ROS 2 Jazzy 已安装于 `/opt/ros/jazzy`; 日志变量已定义.

构建对照: PC 环境, 编译与同步见 [M1.4.1](reproduction.md#m1-4-1). 若 PC 上 `install/setup.bash` 不存在或 `minimal_test` 未编译, 先执行以下构建型命令 (不归档日志):

```bash
cd ~/Documents/TurtleBot3_TX2NX_ws
source /opt/ros/jazzy/setup.bash
colcon build --packages-select minimal_test
```

若 PC 当前 shell 为 zsh, 上述命令与下方验证命令中的 `/opt/ros/jazzy/setup.bash` 必须替换为 `/opt/ros/jazzy/setup.zsh`; 工作区 `install/setup.bash` 必须替换为 `install/setup.zsh`. 只有 bash 使用 `.bash`.

PC 侧 ROS 2 与本地编译产物:

```bash
set -o pipefail
{ source /opt/ros/jazzy/setup.bash; source install/setup.bash; ros2 pkg prefix minimal_test; ros2 --help | head -n 3; } 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-pc-ros2.log"
```

判据: 命令退出码 0, `ros2 pkg prefix minimal_test` 输出工作区 `install/minimal_test` 路径.

同步完整性:

```bash
set -o pipefail
ssh changli@192.168.60.2 'cd ~/TurtleBot3_TX2NX_ws && ls docs/M1/reproduction.md docs/M1/revalidation.md docs/M1/experiments.md docker/jazzy_minimal/Dockerfile docker/cuda_test/Dockerfile src/minimal_test/package.xml models/yolov8n.onnx' 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-sync-check.log"
```

判据: 列出的文件全部存在, 退出码 0.

## 5. M1.5 NX 侧镜像与 engine 产物验证

准备: 第 1 节完成; PC 的 Clash 已启动; NX 的 Docker 服务运行正常. 以下验证全部在 NX 上执行, 工作目录为 `~/TurtleBot3_TX2NX_ws`.

构建对照: 镜像与 engine 见 [M1.5.1](reproduction.md#m1-5-1).

产物检查:

```bash
cd ~/TurtleBot3_TX2NX_ws
docker info >/dev/null 2>&1 && echo 'docker: OK' || echo 'docker: unavailable or permission denied'
for image in jazzy_minimal:arm64 cuda_test; do
  docker image inspect "$image" >/dev/null 2>&1 && echo "$image: OK" || echo "$image: MISSING"
done
test -s models/yolov8n.engine && echo 'models/yolov8n.engine: OK' || echo 'models/yolov8n.engine: MISSING or empty'
```

任一项非 `OK` 时停止, 按构建对照只重做缺失产物对应的命令.

### 5.1 镜像产物

构建对照: [M1.5.1](reproduction.md#m1-5-1) 的 `docker build`.

```bash
set -o pipefail
docker image inspect jazzy_minimal:arm64 cuda_test --format '{{.RepoTags}} {{.Id}} {{.Architecture}}' 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-nx-images.log"
```

判据: 两个镜像的架构均为 `arm64`, 日志记录镜像 ID.

### 5.2 容器环境与 TensorRT 链接

构建对照: 镜像 [M1.5.1](reproduction.md#m1-5-1); 宿主 TensorRT 与挂载清单 [M1.3.3](reproduction.md#m1-3-3).

```bash
set -o pipefail
docker run -i --rm jazzy_minimal:arm64 bash <<'EOF' 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-container-os.log"
uname -r
cat /etc/os-release
g++ --version | head -n 1
EOF
```

判据: 容器内 `uname -r` 为 `4.9.337-tegra`, 发行版为 Ubuntu 24.04, `g++` 可用并记录版本.

容器内 TensorRT 库可见, 且 `g++` 可编译链接宿主挂载的 TensorRT 8.2:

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

判据: `ldconfig` 列出 `libnvinfer`, 编译链接退出码 0, 运行输出 `TensorRT version: 8201`.

### 5.3 Jazzy 节点通信

构建对照: 镜像构建 [M1.5.1](reproduction.md#m1-5-1).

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
  grep -c "Publishing:" /tmp/m1-ros2-launch.log
  grep -c "Received:" /tmp/m1-ros2-launch.log
EOF
```

判据: `/topic` 可见, `echo` 收到 `count:` 开头的消息, 发布频率约 10 Hz, launch 日志首末消息时间间隔不少于 30 s, 订阅端接收计数不少于 285. 端到端延迟当前未设判据, 不纳入 M1 验收.

### 5.4 CUDA 直通

构建对照: `cuda_test` 镜像构建 [M1.5.1](reproduction.md#m1-5-1).

```bash
set -o pipefail
docker run -i --rm cuda_test sh <<'EOF' 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-cuda-devicequery.log"
nvcc --version
nvcc -o /tmp/deviceQuery deviceQuery.cu && /tmp/deviceQuery
EOF
```

判据: `nvcc` 可用, `deviceQuery` 输出设备数为 1, 计算能力为 6.2, 设备名为 NVIDIA Tegra X2 或同类 Tegra 设备.

### 5.5 TensorRT engine 与 YOLO 推理

构建对照: ONNX 导出与 engine 转换 [M1.5.1](reproduction.md#m1-5-1).

engine 文件与模型哈希:

```bash
set -o pipefail
{ ls -l models/yolov8n.onnx models/yolov8n.engine; sha256sum models/yolov8n.onnx models/yolov8n.engine; } 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-trt-engine-file.log"
```

判据: engine 与 ONNX 文件均存在且非空, 日志记录两者 SHA-256.

engine 推理:

```bash
set -o pipefail
/usr/src/tensorrt/bin/trtexec --loadEngine=models/yolov8n.engine --iterations=10 --avgRuns=10 2>&1 | tee "$M1_LOG_DIR/$M1_DATE-m1-trt-infer.log"
```

判据: 退出码 0, 日志包含 GPU 计算耗时与吞吐; 记录推理帧率并对照设计 10 至 15 FPS, 若低于 10 FPS 则记录偏差并停止进入 M2.

## 6. 执行顺序、日志归档与停止条件

重复验证按以下顺序执行: 先恢复网络链路 (第 1.1 节), 再校正时钟 (第 1.2 节), 执行 PC 到 NX 同步 (第 1.3 节), 定义日志变量 (第 1.4 节), 然后依次执行 M1.2 网络验证, M1.3 NX 系统与容器运行时验证, M1.4 PC 环境与同步验证, M1.5 镜像与 engine 产物验证, 最后归档日志并更新 `M1/experiments.md`.

```mermaid
flowchart TB
  A["恢复网络链路 第 1.1 节"] --> B["校正时钟 第 1.2 节"] --> C["PC 到 NX 同步 第 1.3 节"] --> D["定义日志变量 第 1.4 节"] --> E["M1.2 网络验证"] --> F["M1.3 NX 系统与容器运行时验证"] --> G["M1.4 PC 环境与同步验证"] --> H["M1.5 镜像与 engine 产物验证"] --> I["日志归档与 M1/experiments.md 更新"]
```

日志归档规则:

1. 验证命令输出的原始 stdout 与 stderr 统一写入执行端的 `experiments/run/`, 命令块在 `bash` 中执行并先执行 `set -o pipefail`.
2. NX 侧日志只临时写入 NX 的 `~/TurtleBot3_TX2NX_ws/experiments/run/`; 验证通过后由 PC 拉取到 PC 的 `experiments/run/`, 再复制到 PC 的 `experiments/logs/M1/`. NX 的 `experiments/logs/` 不保存归档.
3. PC 侧日志验证通过后从 `experiments/run/` 复制到 `experiments/logs/M1/`.
4. 归档时保持原文件名; `experiments/logs/M1/` 目录内只放日志, 不放说明文件; 重复运行只保留一份代表日志; 每条日志必须被 `experiments.md` 引用.
5. 归档日志只在 PC 上存在; `rsync` 命令已排除 `experiments/run` 与 `experiments/logs`, 因此 NX 临时日志不会被同步覆盖或删除, PC 也不需要把归档同步回 NX.

PC 侧日志归档步骤 (在 PC 仓库根执行):

1. 检查 PC 当前运行输出的日志文件名:

```bash
cd ~/Documents/TurtleBot3_TX2NX_ws
ls -l experiments/run/
```

2. 人工确认通过验证且需要保留的日志, 按 `experiments.md` 的日志索引确定文件名, 复制到归档目录:

```bash
cp experiments/run/<日志名>.log experiments/logs/M1/
```

NX 侧日志归档到 PC 的详细步骤 (在 PC 仓库根执行):

1. 在 PC 上创建临时目录与归档目录:

```bash
cd ~/Documents/TurtleBot3_TX2NX_ws
mkdir -p experiments/run experiments/logs/M1
```

2. 确认 NX 侧本次验证产生的临时日志列表:

```bash
ssh changli@192.168.60.2 'ls -l ~/TurtleBot3_TX2NX_ws/experiments/run/'
```

3. 只拉取人工确认需要保留的日志到 PC 的临时目录; 下面以日期变量方式示例, `<日志名>` 替换为实际文件名, 支持多个文件名:

```bash
rsync -avz -e ssh \
  'changli@192.168.60.2:~/TurtleBot3_TX2NX_ws/experiments/run/<日志名>.log' \
  experiments/run/
```

若需要一次拉取多条日志, 不把通配符写进远程路径, 改为拉取整个临时目录后在 PC 上筛选 (或使用 `--include`/`--exclude` 过滤器):

```bash
rsync -avz -e ssh \
  'changli@192.168.60.2:~/TurtleBot3_TX2NX_ws/experiments/run/' \
  experiments/run/
```

或只匹配指定文件名:

```bash
rsync -avz -e ssh \
  --include '2026-12-17-m1-nx-*.log' --exclude '*' \
  'changli@192.168.60.2:~/TurtleBot3_TX2NX_ws/experiments/run/' \
  experiments/run/
```

4. 人工检查 PC 临时目录中的内容与判据一致后, 复制到归档目录, 保持原文件名:

```bash
cp experiments/run/<日志名>.log experiments/logs/M1/
```

5. 归档后清理临时目录中的重复输出; NX 侧 `experiments/run/` 定期清空; 不要用 `rsync --delete` 将 PC 的 `experiments/run/` 反向同步到 NX.

任一验证不通过时停止后续步骤, 按 `../troubleshooting.md` 记录并修复, 再从失败的验证项重新执行; 失败日志保留在执行端的 `experiments/run/` 供定位.
