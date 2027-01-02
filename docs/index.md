# 文档索引

按依赖顺序阅读, 后一项以前一项的产物为前置条件. 阶段完成状态见 `../README.md`, 实测数值与达标结论见各阶段 `experiments.md`.

| 顺序 | 文档 | 内容 | 前置 |
| --- | --- | --- | --- |
| 1 | `design.md` | 最终目标, 当前范围, 模型公式, 接口, 实现边界与判据 | 无 |
| 2 | `M1/reproduction.md` | M1 首次部署与重建 | `design.md` |
| 3 | `M1/revalidation.md` | M1 非破坏性重复验证, 日志归档与临时镜像清理 | M1 首次部署完成 |
| 4 | `M1/experiments.md` | M1 实测结果, 偏差与日志索引 | M1 验证日志已归档 |
| 5 | `M2/reproduction.md` | M2 接线, 当前镜像组成与构建, 数据流实验, 样本采集与临时镜像清理 | M1 完成 |
| 6 | `M2/experiments.md` | M2 实测结果, 偏差与日志索引 | M2 日志已归档 |
| 7 | `M3/reproduction.md` | M3 检测节点接口, 源码, 构建, 联合实验与临时镜像清理 | M1, M2 完成 |
| 8 | `M3/experiments.md` | M3 实测结果, 偏差与日志索引 | M3 日志已归档 |
| 9 | `M4/reproduction.md` | M4 复现: 目标, 步骤, 素材, 命令, 日志与验收 | M1 至 M3 完成 |
| 10 | `M5/reproduction.md` 至 `M9/reproduction.md` | M5 至 M9 复现: 目标, 输入, 产物, 验收门与约束 | 前一阶段复现 |
| 11 | `troubleshooting.md` | 故障现象, 原因与处置 | 按需查阅 |
| 12 | `references.md` | 文献, 硬件器件与仿真工具资料 | 按需查阅 |

## 约定

1. 构建, 实验与重复验证命令只写在对应阶段的 `reproduction.md`; M1 重复验证命令只写在 `M1/revalidation.md`. 其他文档用链接引用, 不复制命令.
2. M1 的 `reproduction.md` 含分区, 格式化与删除 Docker 数据目录等覆写操作, 非破坏性验证单独放在 `M1/revalidation.md`. M2 与 M3 不含这类覆写操作, 验证命令写在各自 `M2/reproduction.md` 与 `M3/reproduction.md`.
3. 阶段完成状态总览写在 `README.md` 的"当前状态"; 各阶段实测数值, 达标结论与偏差写在对应 `M<编号>/experiments.md`; 设计文档只写判据, 公式与实现边界.
4. 归档日志只保存在 PC 的 `experiments/logs/<阶段>/`, 文件名为 `YYYY-MM-DD-m<编号>-<主题>.log` 或对应的 `.png`, `.csv`; 临时日志写入执行端 `experiments/run/`, 该目录不入库并定期清空.
5. 通过验证且支撑结论的日志由人工从执行端复制到 PC 归档目录, 保持原文件名; 归档目录内不放说明文件; 未被 `experiments.md` 引用的日志不归档.
6. NX 不保存唯一归档, PC 到 NX 的同步排除 `experiments/run` 与 `experiments/logs`.
7. 设计推导与当前实现边界写在 `design.md`; 文献与硬件资料写在 `references.md`; 故障处置写在 `troubleshooting.md`.
8. 机器相关参数 (IP, 路径, 端口, 设备节点) 集中在对应阶段的 `reproduction.md` 与 `revalidation.md`.
9. 修改任一文档后运行 `markdownlint-cli2`.
