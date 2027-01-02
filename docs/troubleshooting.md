# 故障与诊断

按"现象, 原因, 处置"组织. 复现命令见对应阶段的 `M<编号>/reproduction.md`, M1 重复验证见 `M1/revalidation.md`, 判据见 `design.md`.

## 1. 代理与网络

### 1.1 `docker info` 报 `errors pretty printing info`

现象: 普通用户执行 `docker info` 失败.

原因: 当前用户尚未处于 `docker` 组, 命令缺少 `sudo`.

处置: 执行 `sudo docker info`; 重新登录使 `usermod -aG docker` 生效.

### 1.2 拉取镜像报 `context deadline exceeded`

现象: NX 上 `docker run` 拉取镜像超时.

原因: `dockerd` 代理地址写成 PC 的 Wi-Fi IP (`192.168.43.216`), NX 经直连链路访问不到该网段; 或只设置了小写代理变量而大写仍为旧值 `127.0.0.1:10809`.

处置: 代理地址改为 PC 直连 IP `192.168.60.1`; CLI 与 `dockerd` 分别配置; 四个大小写变量同时设置; 修改 drop-in 后执行 `daemon-reload` 与 `restart`.

### 1.3 代理仅对小写变量生效

现象: 设置了 `http_proxy`/`https_proxy`, 但 CLI 仍走旧代理.

原因: Go 解析代理时大写优先, `HTTP_PROXY`/`HTTPS_PROXY` 的旧值覆盖小写.

处置: 同时设置大写与小写, 或清除旧的大写变量.

## 2. nvcr.io 与 NGC

### 2.1 `denied: requested access to the resource is denied`

现象: `docker login nvcr.io` 成功前, 拉取被拒.

原因: `nvcr.io` 的镜像需 NGC 账号认证.

处置: 用用户名 `$oauthtoken` 与账号设置中生成的 API Key 登录:

```bash
echo '<NGC_API_KEY>' | docker login nvcr.io -u '$oauthtoken' --password-stdin
```

### 2.2 `docker manifest inspect` 登录后仍被拒

现象: `docker login` 成功, `docker manifest inspect` 仍返回未授权.

原因: `docker manifest` 是较旧的实验性命令, 对需要 Bearer token 的 registry 凭据处理不佳.

处置: 改用 `docker pull` 验证标签与认证, 不依赖 `manifest inspect`.

## 3. GPU 与 TensorRT 挂载

### 3.1 容器内没有 GPU 设备节点

现象: `docker run ... ls /dev` 看不到 `nvhost-*`; 而 l4t-base 容器可见.

原因: 普通镜像未声明 GPU 可见性, NVIDIA runtime 默认不挂载设备与库; NGC 的 l4t 镜像内置了 `NVIDIA_*` 变量.

处置: 在镜像中设置:

```dockerfile
ENV NVIDIA_VISIBLE_DEVICES=all
ENV NVIDIA_DRIVER_CAPABILITIES=all
```

### 3.2 容器内 `ldconfig -p` 无 `libnvinfer`

现象: 宿主有 TensorRT, 容器内无库.

原因: 宿主未安装 TensorRT; 或 runtime 挂载清单不含 TensorRT; 或清单条目格式错误.

处置:

1. 确认宿主安装 TensorRT (`nvidia-tensorrt`).
2. 把库加入 `/etc/nvidia-container-runtime/host-files-for-container.d/l4t.csv`, 条目格式为 `lib, <路径>` (逗号分隔).
3. 修改后重启 `dockerd`.

### 3.3 编译报找不到 `NvInfer.h`

现象: `g++` 报 `NvInfer.h: No such file or directory`.

原因: runtime 只挂库与设备, 不挂头文件.

处置: 运行时挂载宿主 include 目录, 编译时用 `-idirafter` 排在系统头之后:

```bash
-v /usr/include/aarch64-linux-gnu:/opt/host-include:ro
-v /usr/local/cuda-10.2/include:/opt/cuda-include:ro

g++ ... -idirafter /opt/host-include -idirafter /opt/cuda-include
```

### 3.4 链接 `libnvinfer` 报 `libnvmedia`/`libnvdla`/`libEGL` 未定义

现象: 链接阶段大量 `undefined reference to NvMedia*`, `nvdla::*`, `egl*`.

原因: Jetson 的 `libnvinfer` 依赖图形栈, 库位于 `tegra/` 子目录, 链接器不搜索该目录; `libEGL.so.1` 未在挂载清单.

处置: 链接加 `-L/usr/lib/aarch64-linux-gnu/tegra` 与 `-Wl,-rpath-link,...`; 运行加 `LD_LIBRARY_PATH`; 把 `libEGL.so.1` 与 `libGLdispatch.so.0` 加入清单.

## 4. 同步

### 4.1 `rsync --delete` 删除 NX 的 engine

现象: 同步后 NX 的 `models/` 目录下 engine 消失; 使用 `--exclude '*.engine'` 通配符排除时仍可能出现该现象.

原因: engine 由 NX 生成, PC 侧没有, `--delete` 会删除目标端多余文件; 若排除参数中的通配符未引用或在 zsh 等交互 shell 中提前展开, rsync 实际收到的规则不再是预期的 `*.engine`, 目标端 engine 仍会被删除.

处置: 主同步命令排除整个 `models` 目录 (`--exclude 'models'`), 用独立的不带 `--delete` 的 `rsync models/ ...` 同步模型资产; 不使用通配符排除 engine.

### 4.2 远程路径通配符不被展开

现象: 执行 `rsync ... 'changli@192.168.60.2:~/TurtleBot3_TX2NX_ws/experiments/run/2026-12-17-m1-nx-*.log' experiments/run/` 报 `link_stat ... failed: No such file or directory`.

原因: 远程路径中的通配符由远端 shell 展开; 加引号后原样传给远端 rsync, 远端 rsync 按字面路径查找, 不展开 `*`.

处置: 拉取远端目录后在本地筛选, 或用本地 `--include`/`--exclude` 过滤器匹配; 例如 `rsync -avz -e ssh --include '2026-12-17-m1-nx-*.log' --exclude '*' 'changli@192.168.60.2:~/TurtleBot3_TX2NX_ws/experiments/run/' experiments/run/`.

## 5. 容器构建与 apt

### 5.1 `docker build` 中 `apt-get update` 全部输出 `Ign`

现象: 构建 `jazzy_minimal:arm64` 时 `apt-get update` 对 `archive.ubuntu.com`, `security.ubuntu.com`, `packages.ros.org` 全部输出 `Ign:` 后报解析或连接失败.

原因: `docker build` 的 `RUN apt-get` 在构建容器内执行, 不会自动使用 NX 宿主 shell 的代理变量; 仅配置 `dockerd` 代理只保证镜像拉取, 不保证构建容器内 `apt` 走 HTTP 代理. NX 只有直连链路, 容器内无法解析公网域名时表现为全部 `Ign`.

处置:

1. 检查 PC 侧 Clash 已启动, 监听 `0.0.0.0:7897`; NX 到 `192.168.60.1:7897` 可访问.
2. 构建命令显式传入 HTTP/HTTPS 代理 build-arg (大小写各一组), 具体见 `M1/reproduction.md` 与 `M2/reproduction.md` 的 `docker build` 命令.
3. 验证代理链路:

```bash
curl -sI -x http://192.168.60.1:7897 http://archive.ubuntu.com/ubuntu/ | head -n 1
curl -sI -x http://192.168.60.1:7897 https://packages.ros.org/ros2/ubuntu/ | head -n 1
```

若返回 HTTP 响应头, 则构建容器经同样代理可访问软件源.

## 6. 传感器驱动

### 6.1 D435 以 USB 2.1 端口连接并提示性能降低

现象: 驱动日志出现 `Device 143422073961 is connected using a 2.1 port. Reduced performance is expected`.

原因: NX 与 D435 之间的 USB 链路协商为 USB 2.1, 未达到 D435 数据手册要求的 USB 3.0 链路 [H3].

处置: 检查 USB-C 线缆是否支持 USB 3 数据, 检查所接 NX USB 端口是否支持 USB 3. 若当前彩色与深度话题频率满足判据, 可保留日志并在 `M2/experiments.md` 或 `M3/experiments.md` 记录为偏差; 若帧率不足, 更换线缆或端口后重新执行对应实验.

### 6.2 D435 报 `rgb_camera.power_line_frequency` 超出范围

现象: 驱动日志出现 `Could not set param: rgb_camera.power_line_frequency with 3 Range: [0, 2]`.

原因: 驱动默认请求值 3 超出该设备模式允许的范围 0 至 2, 驱动拒绝设置该参数后继续启动.

处置: 该告警不阻止节点启动, 当前流程不修改该参数. 若图像流正常, 保留日志并按偏差记录; 若需要消除告警, 通过 `rs_launch.py` 参数把 `rgb_camera.power_line_frequency` 设为 0 至 2 内的合法值 [H6].

### 6.3 D435 报 `Depth stream start failure` 硬件通知

现象: `2026-12-30-m2-nx-d435-visual.log` 中出现 `Hardware Notification:Depth stream start failure`, 同一次运行的深度图像仍生成且有效比例为 0.7014.

原因: 驱动启动阶段的一次硬件通知; 日志没有给出更细的根因, 不能仅凭该通知判定设备故障.

处置: 检查同一日志中深度话题是否存在以及 `capture_m2_visual.py` 的深度有效比例输出. 若深度样本有效, 记录为偏差并继续; 若深度话题缺失或有效比例为 0, 重新插拔 USB 线缆, 按 6.1 检查链路后重试, 仍失败时保留完整驱动日志.

## 7. 检测节点

### 7.1 TensorRT 报 `Using an engine plan file across different models of devices`

现象: `semantic_detector` 启动日志出现 `Using an engine plan file across different models of devices is not recommended and is likely to affect performance or even cause errors`.

原因: 加载的 engine 计划文件不是在当前设备型号上首次生成, TensorRT 给出兼容性警告. 当前 engine 仍能反序列化并完成推理.

处置: 若节点正常加载并通过 M3 判据, 在 `M3/experiments.md` 记录为偏差. 若反序列化失败或推理结果异常, 在目标 NX 上按 `M1/reproduction.md` 的 M1.5.1 重新用 `trtexec` 生成 engine, 再按 M1 推理验证核对后重跑 M3.

### 7.2 启动初期 `ros2 topic list` 看不到检测话题

现象: `ros2 topic list` 未列出 `/semantic_detector/detections` 并出现发现警告, 稍后 `ros2 topic echo` 与 `ros2 topic hz` 可以收到消息.

原因: ROS 2 节点发现需要时间, 命令在节点启动 5 s 后立即执行, 发现尚未完成.

处置: 以稍后的 `ros2 topic echo` 与 `ros2 topic hz` 结果为准; 若始终无话题, 查看检测节点日志是否出现 `startup failed` 或 `Engine loaded`, 并按 3.3 与 3.4 检查头文件, 库路径和 engine.

### 7.3 检测标签与标注图像可能不同帧

现象: 采集脚本输出 5 个检测标签, 而同一帧的标注图像框数量以 PNG 为准; 两者不一定能由脚本证明同帧.

原因: `capture_m3_visual.py` 分别订阅并缓存标注图像与检测数组, 不比较 `header.stamp`.

处置: 对当前 M3 验收, 标注图像本身由检测节点在同一回调中绘制并发布, 框与标签对应关系以 PNG 为准; 检测字段与频率以 `echo` 和 `hz` 日志为准. 若需要脚本级同帧证据, 应修改采集脚本按 `header.stamp` 配对后再归档, 当前未实现.
