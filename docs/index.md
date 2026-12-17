# 文档索引

本仓库文档按职责拆分, 一个事实只有一个家. 新会话按下列顺序进入.

## 1. 阅读路径

1. `README.md`: 项目定位, 当前状态, 仓库地图, 最短自检.
2. `docs/index.md`: 本文件, 文档职责与约定.
3. `docs/design.md`: 研究定位, 架构, 设计决策与判据.
4. `docs/M1/revalidation.md`: M1 重复验证, 前置恢复, 验证命令与日志归档规则.
5. `docs/M1/experiments.md`: M1 实测数值, 日志索引与偏差.
6. `docs/troubleshooting.md`: 实际故障与诊断.
7. `docs/references.md`: 一手文献与详细要点.
8. `docs/M1/reproduction.md`: 首次部署与重建命令, 含覆写型操作, 日常验证不执行.

## 2. 文档职责

| 文档 | 回答的问题 | 单一来源 |
| --- | --- | --- |
| `design.md` | 为什么这样设计, 依据是什么 | 设计决策与判据 |
| `M<编号>/reproduction.md` | 首次部署或重建时准备哪些材料, 按什么顺序执行哪些构建命令 | 部署与构建命令 |
| `M<编号>/revalidation.md` | 已完成部署后如何恢复前置状态并重复执行验证 | 验证命令与日志捕获 |
| `M<编号>/experiments.md` | 该阶段实测多少, 是否达标, 日志在哪里, 偏离为何 | 数值与日志索引 |
| `troubleshooting.md` | 出现某故障如何定位与处置 | 故障处置 |
| `references.md` | 结论来自哪篇文献, 文献方法与可复用数值 | 文献条目与要点 |

## 3. 约定

1. 部署与构建命令只写在对应阶段的 `M<编号>/reproduction.md`, 验证命令只写在对应阶段的 `M<编号>/revalidation.md`, 其他文档用链接引用, 不复制.
2. 数值只写在对应阶段的 `M<编号>/experiments.md`; 原始日志按阶段归档到 PC 的 `experiments/logs/<阶段>/`.
3. 临时日志统一写入执行端的 `experiments/run/`, 该目录不入库, 定期清空; 通过验证且支撑结论的日志由人工复制到 PC 的 `experiments/logs/<阶段>/`, 保持原文件名, 目录内不放说明文件; NX 不保存唯一归档, 同步时排除 `experiments/run` 与 `experiments/logs`.
4. 设计推导只写在 `design.md`; 文献只写在 `references.md`.
5. 机器相关参数 (IP, 路径, 端口) 集中在对应阶段 `reproduction.md` 与 `revalidation.md` 的约定一节.
6. 进度, 变更与历史以版本控制记录为准, 不在文档复述.
7. 修改任一文档后运行 `markdownlint-cli2`.

## 4. 当前阶段

里程碑 M1 (环境与工具链基线) 已按 `M1/revalidation.md` 完成复测并归档日志, 实测结果见 `M1/experiments.md`. M2 及后续阶段按 `design.md` 的里程碑推进, 各自建立 `M<编号>/` 目录.
