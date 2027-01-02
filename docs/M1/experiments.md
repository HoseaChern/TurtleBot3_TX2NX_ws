# M1 环境与工具链基线: 实验记录

本文是 M1 阶段实测数值的唯一来源. 首次部署命令见同目录 `reproduction.md`, 验证与重复验证命令见同目录 `revalidation.md`, 设计判据见 `../design.md`. M1 已于 2026-12-17 按新日志规范完成复测, 归档日志位于 `experiments/logs/M1/`. 下表中的日志文件名均指该目录下的文件.

## 1. M1 日志规则

1. 验证命令的原始 stdout 与 stderr 统一写入执行端的 `experiments/run/`, 命令块在 `bash` 中执行并先执行 `set -o pipefail`.
2. 验证通过后由人工复制到 PC 的 `experiments/logs/M1/`, 保持原文件名; 目录内只放日志, 不放 `README.md`. NX 侧只保留临时 `experiments/run/`, 不保存归档; 同步排除 `experiments/run` 与 `experiments/logs`.
3. 命名格式为 `YYYY-MM-DD-m1-<主题>.log`, 只记录命令原始输出, 不添加手写字段头, 不伪造输出.
4. 同一状态或结论的重复运行只保留一份代表日志; 未被本文引用的日志不归档.
5. 验证失败时停止后续步骤, 失败日志保留在执行端 `experiments/run/` 供定位, 只有被 `troubleshooting.md` 或本文偏差分析引用时才归档.

## 2. M1 日志索引

| 验证归类          | 验证项                      | 执行端 | 日志文件名                             |
| ----------------- | --------------------------- | ------ | -------------------------------------- |
| M1.2 网络         | PC 链路与连通性             | PC     | `2026-12-17-m1-pc-network.log`         |
| M1.2 网络         | NX 链路                     | NX     | `2026-12-17-m1-nx-network.log`         |
| M1.2 网络         | iperf3 服务端               | NX     | `2026-12-17-m1-nx-iperf-server.log`    |
| M1.2 网络         | iperf3 客户端               | PC     | `2026-12-17-m1-pc-iperf.log`           |
| M1.3 系统         | NX 宿主系统                 | NX     | `2026-12-17-m1-nx-os.log`              |
| M1.3 系统         | NX 存储与 swap              | NX     | `2026-12-17-m1-nx-storage.log`         |
| M1.3 系统         | NX Docker 与 runtime        | NX     | `2026-12-17-m1-nx-docker.log`          |
| M1.3 系统         | NX 宿主 TensorRT 与挂载清单 | NX     | `2026-12-17-m1-nx-trt-host.log`        |
| M1.3 系统         | NX 代理连通性               | NX     | `2026-12-17-m1-nx-proxy.log`           |
| M1.4 PC 与同步    | PC ROS 2 与本地编译产物     | PC     | `2026-12-17-m1-pc-ros2.log`            |
| M1.4 PC 与同步    | PC 同步完整性               | PC     | `2026-12-17-m1-sync-check.log`         |
| M1.5 产物与工具链 | NX 镜像产物                 | NX     | `2026-12-17-m1-nx-images.log`          |
| M1.5 产物与工具链 | 容器发行版与编译工具        | NX     | `2026-12-17-m1-container-os.log`       |
| M1.5 产物与工具链 | 容器 TensorRT 库与链接      | NX     | `2026-12-17-m1-container-trt-link.log` |
| M1.5 产物与工具链 | Jazzy 节点通信              | NX     | `2026-12-17-m1-ros2-comm.log`          |
| M1.5 产物与工具链 | CUDA 直通                   | NX     | `2026-12-17-m1-cuda-devicequery.log`   |
| M1.5 产物与工具链 | TensorRT engine 文件与哈希  | NX     | `2026-12-17-m1-trt-engine-file.log`    |
| M1.5 产物与工具链 | TensorRT engine 推理        | NX     | `2026-12-17-m1-trt-infer.log`          |

## 3. M1.2 网络验证

| 项                 | 判据                                       | 实测                                                       | 状态   | 日志                                                              |
| ------------------ | ------------------------------------------ | ---------------------------------------------------------- | ------ | ----------------------------------------------------------------- |
| PC 直连地址        | `enp8s0` 为 `192.168.60.1/24`              | `192.168.60.1/24` UP                                       | 通过   | `2026-12-17-m1-pc-network.log`                                    |
| PC 链路速率        | 协商速率 `1000Mb/s`                        | `1000Mb/s`, Full                                           | 通过   | `2026-12-17-m1-pc-network.log`                                    |
| PC 到 NX 连通性    | `ping` 丢包率 0                            | 3 发 3 收, 0% 丢包                                         | 通过   | `2026-12-17-m1-pc-network.log`                                    |
| NX 直连地址        | `eth0` 为 `192.168.60.2/24`                | `192.168.60.2/24` UP                                       | 通过   | `2026-12-17-m1-nx-network.log`                                    |
| NX 链路速率        | 协商速率 `1000Mb/s`                        | `1000Mb/s`, Full                                           | 通过   | `2026-12-17-m1-nx-network.log`                                    |
| `ethtool` 权限提示 | PC 与 NX 的 netlink/WOL 提示不判失败       | PC `netlink error`, NX WOL 提示, 不影响速率判读            | 不适用 | `2026-12-17-m1-pc-network.log`, `2026-12-17-m1-nx-network.log`    |
| iperf3 带宽        | 客户端与服务端无报错, 链路线速 1 Gbps 量级 | PC 发送 925 Mbits/s, 接收 924 Mbits/s; NX 接收 921 Mbits/s | 通过   | `2026-12-17-m1-nx-iperf-server.log`, `2026-12-17-m1-pc-iperf.log` |

## 4. M1.3 NX 系统与容器运行时验证

| 项                | 判据                                            | 实测                                                                               | 状态 | 日志                            |
| ----------------- | ----------------------------------------------- | ---------------------------------------------------------------------------------- | ---- | ------------------------------- |
| NX 宿主内核       | `uname -r` 为 `4.9.337-tegra`                   | `4.9.337-tegra`                                                                    | 通过 | `2026-12-17-m1-nx-os.log`       |
| NX 宿主发行版     | Ubuntu 18.04 aarch64                            | Ubuntu 18.04.6 LTS aarch64                                                         | 通过 | `2026-12-17-m1-nx-os.log`       |
| NVMe 挂载         | `/mnt/nvme0n1p1` 已挂载                         | `/dev/nvme0n1p1` 挂载于 `/mnt/nvme0n1p1`, 可用 94G                                 | 通过 | `2026-12-17-m1-nx-storage.log`  |
| Swap              | 16G swapfile `/mnt/nvme0n1p1/16GB.swap` 生效    | 16G file 生效, 另有 zram swap                                                      | 通过 | `2026-12-17-m1-nx-storage.log`  |
| Docker runtime    | 默认 runtime 为 `nvidia`                        | Runtimes 含 `nvidia`, Default Runtime `nvidia`                                     | 通过 | `2026-12-17-m1-nx-docker.log`   |
| Docker 数据根目录 | `/mnt/nvme0n1p1/docker`                         | `/mnt/nvme0n1p1/docker`                                                            | 通过 | `2026-12-17-m1-nx-docker.log`   |
| 宿主 TensorRT 库  | 四个 `libnvinfer` 相关库存在                    | 四个 `.so.8.2.1` 文件存在                                                          | 通过 | `2026-12-17-m1-nx-trt-host.log` |
| runtime 挂载清单  | `l4t.csv` 含 TensorRT 与图形栈条目              | 含 `libnvinfer`, `libnvonnxparser`, `libnvparsers`, `libEGL`, `libGLdispatch` 条目 | 通过 | `2026-12-17-m1-nx-trt-host.log` |
| 代理连通性        | `docker info` 显示代理, `curl` 返回 HTTP 响应头 | HTTP/HTTPS Proxy 指向 `192.168.60.1:7897`, `HTTP/1.1 200 Connection established`   | 通过 | `2026-12-17-m1-nx-proxy.log`    |

## 5. M1.4 PC 环境与同步验证

| 项                  | 判据                                          | 实测                                                               | 状态 | 日志                           |
| ------------------- | --------------------------------------------- | ------------------------------------------------------------------ | ---- | ------------------------------ |
| PC ROS 2 与编译产物 | `ros2 pkg prefix minimal_test` 输出工作区路径 | `/home/changli/Documents/TurtleBot3_TX2NX_ws/install/minimal_test` | 通过 | `2026-12-17-m1-pc-ros2.log`    |
| 同步完整性          | NX 侧关键文件全部存在                         | 7 个关键文件全部存在                                               | 通过 | `2026-12-17-m1-sync-check.log` |

## 6. M1.5 NX 侧镜像与 engine 产物验证

### 6.1 镜像产物

| 项       | 判据                                              | 实测                                                                                                                                                                                          | 状态 | 日志                          |
| -------- | ------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---- | ----------------------------- |
| 镜像架构 | `jazzy_minimal:arm64` 与 `cuda_test` 均为 `arm64` | 两者均为 `arm64`                                                                                                                                                                              | 通过 | `2026-12-17-m1-nx-images.log` |
| 镜像 ID  | 日志记录两个镜像 ID                               | `jazzy_minimal:arm64` `sha256:6aed68e6677e21b0ecb22000a80e75407b5c539c3d0a571b9838f10f49e4f992`; `cuda_test:latest` `sha256:27e8099d18d243dca2896ccc3d562244ff3b3dadd6b0203bd111b529c55033f2` | 通过 | `2026-12-17-m1-nx-images.log` |

### 6.2 容器环境与 TensorRT 链接

| 项                  | 判据                                 | 实测                                                                     | 状态 | 日志                                   |
| ------------------- | ------------------------------------ | ------------------------------------------------------------------------ | ---- | -------------------------------------- |
| 容器内核            | 容器内 `uname -r` 为 `4.9.337-tegra` | `4.9.337-tegra`                                                          | 通过 | `2026-12-17-m1-container-os.log`       |
| 容器发行版          | Ubuntu 24.04                         | Ubuntu 24.04.5 LTS, g++ 13.3.0                                           | 通过 | `2026-12-17-m1-container-os.log`       |
| 容器内 `libnvinfer` | `ldconfig -p` 含 `libnvinfer`        | `libnvinfer.so.8` 与 `libnvinfer_plugin.so.8` 可见                       | 通过 | `2026-12-17-m1-container-trt-link.log` |
| gcc 链接 TensorRT   | 编译链接退出码 0, 输出 `8201`        | 退出码 0, 输出 `TensorRT version: 8201`, 仅 `destroy()` deprecation 警告 | 通过 | `2026-12-17-m1-container-trt-link.log` |

### 6.3 Jazzy 节点通信

| 项         | 判据                                                         | 实测                                        | 状态   | 日志                          |
| ---------- | ------------------------------------------------------------ | ------------------------------------------- | ------ | ----------------------------- |
| 发布与订阅 | `/topic` 可见, 收到 `count:` 消息                            | `/topic` 可见, `echo` 收到 `count: 55`      | 通过   | `2026-12-17-m1-ros2-comm.log` |
| 发布频率   | 设计 10 Hz                                                   | 平均约 10.0 Hz                              | 通过   | `2026-12-17-m1-ros2-comm.log` |
| 消息计数   | launch 日志首末消息时间间隔不少于 30 s, 订阅端接收不少于 285 | 时间跨度约 33.3 s, 发布 334 条, 订阅 334 条 | 通过   | `2026-12-17-m1-ros2-comm.log` |
| 端到端延迟 | 未设判据, 不纳入 M1 验收                                     | 未测                                        | 不适用 | 无                            |

### 6.4 CUDA 直通

| 项        | 判据                      | 实测                 | 状态 | 日志                                 |
| --------- | ------------------------- | -------------------- | ---- | ------------------------------------ |
| nvcc 可用 | `nvcc --version` 退出码 0 | CUDA 10.2, V10.2.300 | 通过 | `2026-12-17-m1-cuda-devicequery.log` |
| 设备数    | 1                         | 1                    | 通过 | `2026-12-17-m1-cuda-devicequery.log` |
| 设备名    | NVIDIA Tegra X2 或类似    | NVIDIA Tegra X2      | 通过 | `2026-12-17-m1-cuda-devicequery.log` |
| 计算能力  | 6.2                       | 6.2                  | 通过 | `2026-12-17-m1-cuda-devicequery.log` |

### 6.5 TensorRT engine 与 YOLO 推理

| 项                  | 判据                                       | 实测                                                                                                                                                                               | 状态 | 日志                                |
| ------------------- | ------------------------------------------ | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---- | ----------------------------------- |
| ONNX 与 engine 文件 | 均存在且非空, 记录 SHA-256                 | ONNX 12,851,145 字节 `183126237aa48629498e55134390aa2699f038df8c6f863b9aa50bdc7607effe`; engine 13,614,452 字节 `a10cb3bdc284f781dcd73571a62a82a018786fd1f407e99c142642fd1a3000d7` | 通过 | `2026-12-17-m1-trt-engine-file.log` |
| ONNX 转 engine      | 退出码 0, engine 非空                      | 构建型不归档日志, engine 存在且推理通过, 历史观测耗时约 10 分钟                                                                                                                    | 通过 | 无, 由 engine 文件与推理验证覆盖    |
| engine 推理         | 退出码 0, 记录 GPU 耗时与吞吐              | `PASSED TensorRT.trtexec`, 引擎加载 4.15936 s, 78 queries 1.8865 s                                                                                                                 | 通过 | `2026-12-17-m1-trt-infer.log`       |
| 推理帧率 | 设计 10 至 15 FPS, 低于 10 FPS 记录偏差 | Throughput 41.3465 qps; GPU 计算均值 23.7194 ms, 端到端 Host 延迟均值 24.1851 ms, p99 35.2576 ms | 通过 | `2026-12-17-m1-trt-infer.log` |

## 7. M1 偏差

1. 实测 YOLOv8n FP16 engine 吞吐 41.3465 qps, 高于设计假设的 10 至 15 FPS; 端到端推理节点的检测频率不在 M1 验证范围内.
