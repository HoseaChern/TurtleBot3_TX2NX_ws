# 文档索引

本仓库文档按职责拆分, 一个事实只有一个家. 新会话按下列顺序进入.

## 1. 阅读路径

1. `README.md`: 项目定位, 关键结果, 仓库地图, 最短自检.
2. `docs/index.md`: 本文件, 文档职责与约定.
3. `docs/design.md`: 研究定位, 架构, 设计决策与判据.
4. `docs/reproduction.md`: 环境搭建, 构建与实验命令.
5. `docs/experiments.md`: 实测数值与偏差.
6. `docs/troubleshooting.md`: 实际故障与诊断.
7. `docs/references.md`: 一手文献.
8. `docs/literature.md`: 每篇文献的方法, 指标与可复用数值.

## 2. 文档职责

| 文档 | 回答的问题 | 单一来源 |
| --- | --- | --- |
| `design.md` | 为什么这样设计, 依据是什么 | 设计决策与判据 |
| `reproduction.md` | 在新机器上按什么顺序执行哪些命令 | 命令 |
| `experiments.md` | 实测多少, 是否达标, 偏离为何 | 数值 |
| `troubleshooting.md` | 出现某故障如何定位与处置 | 故障处置 |
| `references.md` | 结论来自哪篇文献 | 文献条目 |
| `literature.md` | 每篇文献的方法, 指标与可复用数值 | 文献要点 |

## 3. 约定

1. 命令只写在 `reproduction.md`, 其他文档用链接引用, 不复制.
2. 数值只写在 `experiments.md`, 原始日志归档到 `experiments/logs/`.
3. 设计推导只写在 `design.md`; 文献只写在 `references.md`.
4. 机器相关参数 (IP, 路径, 端口) 集中在 `reproduction.md` 的约定一节.
5. 修改任一文档后运行 `markdownlint-cli2`.

## 4. 当前阶段

里程碑 M1 (环境与工具链) 已完成, 环境验证与实验一至三通过. 后续按 `design.md` 的 M2 至 M6 推进, 每一步的命令补入 `reproduction.md`, 数值补入 `experiments.md`.
