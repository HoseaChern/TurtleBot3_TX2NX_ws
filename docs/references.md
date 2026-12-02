# 参考文献

按首次出现编号. 编号与 `design.md` 的引用一致. 定量结论以原文为准.

## [1] 面向动态环境的巡检机器人轻量级语义视觉 SLAM 框架

余浩扬, 李艳生, 肖凌励, 周继源. 电子与信息学报, 2025, 47(10): 3979-3992.

基于 ORB-SLAM3 的轻量级语义视觉 SLAM, 采用 YOLOv11n-seg 提升动态环境下的鲁棒性与建图精度. 价值: 对应"语义认知 + 动态障碍 + 巡检", 其轻量语义分割与 SLAM 的结合方式可用于平衡 TX2 NX 上的算力分配.

IEEE: H. Yu, Y. Li, L. Xiao, and J. Zhou, "A lightweight semantic visual simultaneous localization and mapping framework for inspection robots in dynamic environments," *Journal of Electronics & Information Technology*, vol. 47, no. 10, pp. 3979-3992, 2025, doi: 10.11999/JEIT250301.

## [2] Build Once, Monitor Continuously: Persistent Semantic Mapping via Autonomous Exploration and Open-Vocabulary Object Updates

S. H. Allu, I. Kadosh, T. Summers, Y. Xiang. IROS 2026 WORLDS Workshop, arXiv:2409.15493.

模块化两阶段系统, 分离几何建图与语义更新; 第二阶段仅更新轻量语义层. 价值: 支撑"自主探索 + 语义地图 + 持续监控"闭环, 其"几何少更新, 语义轻量更新"思想可用于语义层更新机制.

IEEE: S. H. Allu, I. Kadosh, T. Summers, and Y. Xiang, "Build once, monitor continuously: Persistent semantic mapping via autonomous exploration and open-vocabulary object updates," in *Proc. IROS 2026 WORLDS Workshop*, 2026, arXiv:2409.15493.

## [3] SlideSLAM: Sparse, Lightweight, Decentralized Metric-Semantic SLAM for Multirobot Navigation

X. Liu, J. Lei, A. Prabhu, Y. Tao, I. Spasojevic, P. Chaudhari, N. Atanasov, V. Kumar. IEEE Transactions on Robotics, 2025, 41: 6529-6548.

实时去中心化度量-语义 SLAM, 轻量级物体级表示. 价值: 稀疏语义表示可降低 TX2 NX 的语义地图维护开销.

IEEE: X. Liu, J. Lei, A. Prabhu, Y. Tao, I. Spasojevic, P. Chaudhari, N. Atanasov, and V. Kumar, "SlideSLAM: Sparse, lightweight, decentralized metric-semantic SLAM for multirobot navigation," *IEEE Transactions on Robotics*, vol. 41, pp. 6529-6548, 2025, doi: 10.1109/TRO.2025.3629786. arXiv:2406.17249.

## [4] Understanding while Exploring: Semantics-driven Active Mapping

L. Chen, H. Zhan, H. Yin, Y. Xu, P. Mordohai. NeurIPS 2025, arXiv:2506.00225.

主动语义建图, 在执行前预测潜在观测的信息量, 策略性选择视角. 价值: "预测信息量"思路可简化为语义信息增益函数, 无需完整策略网络.

IEEE: L. Chen, H. Zhan, H. Yin, Y. Xu, and P. Mordohai, "Understanding while exploring: Semantics-driven active mapping," in *Advances in Neural Information Processing Systems (NeurIPS)*, 2025, arXiv:2506.00225.

## [5] SeGuE: Semantic Guided Exploration for Mobile Robots

C. Simons, A. Samanta, A. K. Roy-Chowdhury, K. Karydis. IEEE CASE 2025, pp. 2254-2259.

基于下一最佳视角的语义引导探索, 按可见语义特征对候选位姿评分. 价值: 其 NBV 语义评分可直接借鉴, 用于改造前沿探索器的代价函数.

IEEE: C. Simons, A. Samanta, A. K. Roy-Chowdhury, and K. Karydis, "SeGuE: Semantic guided exploration for mobile robots," in *Proc. 2025 IEEE 21st International Conference on Automation Science and Engineering (CASE)*, 2025, pp. 2254-2259, doi: 10.1109/CASE58245.2025.11163756. arXiv:2504.03629.

## [6] SEA: Semantic Map Prediction for Active Exploration of Uncertain Areas

H. Ding, X. Liang, Y. Fang, Y. Wu, J. Shi, J. Huo, W. Li, J. Wu, Y.-K. Lai, Y. Gao. arXiv:2510.19766, 2025.

通过语义地图预测与分层探索策略, 以预测与实际的差异引导探索. 价值: 可只借鉴"语义地图预测不确定区域"的思想, 以规则引擎或信息增益替代强化学习策略.

IEEE: H. Ding *et al.*, "SEA: Semantic map prediction for active exploration of uncertain areas," arXiv:2510.19766, 2025. [Online]. Available: <https://arxiv.org/abs/2510.19766>

## [7] An Adaptive Inspection Planning Approach Towards Routine Monitoring in Uncertain Environments

V. Kottayam Viswanathan, Y. Bai, S. Fredriksson, S. Satpute, C. Kanellakis, G. Nikolakopoulos. ICRA 2026, arXiv:2510.24554.

分层框架: 已知环境模型下全局规划与局部重规划结合. 价值: 支撑事件驱动任务队列的"全局计划 + 局部重规划"结构; 本系统在未知环境边探索边规划, 构成差异化.

IEEE: V. Kottayam Viswanathan, Y. Bai, S. Fredriksson, S. Satpute, C. Kanellakis, and G. Nikolakopoulos, "An adaptive inspection planning approach towards routine monitoring in uncertain environments," in *Proc. IEEE International Conference on Robotics and Automation (ICRA)*, 2026, doi: 10.1109/ICRA57385.2026.11696359. arXiv:2510.24554.

## [8] Time-bounded planning with uncertain task duration distributions

M. Staniaszek, L. Brudermüller, Y. You, R. Bhattacharyya, B. Lacerda, N. Hawes. Robotics and Autonomous Systems, 2025, 186: 104926.

时间约束下处理不确定任务持续时间. 价值: 可借鉴其不确定性建模, 用于任务队列的优先级与重试策略.

IEEE: M. Staniaszek, L. Brudermüller, Y. You, R. Bhattacharyya, B. Lacerda, and N. Hawes, "Time-bounded planning with uncertain task duration distributions," *Robotics and Autonomous Systems*, vol. 186, p. 104926, 2025, doi: 10.1016/j.robot.2025.104926.

## [9] Time-aware Costmap for Smoother and Less Disruptive AMR Navigation With ROS 2

J. Chae, H. Seo, S. Lee, K.-J. Park. International Journal of Control, Automation and Systems, 2025, 23(12).

以自定义图层把动态障碍频繁占据区域的信息集成到全局代价地图. 价值: 时间感知图层的直接技术参考, 可移植到时间先验层.

IEEE: J. Chae, H. Seo, S. Lee, and K.-J. Park, "Time-aware costmap for smoother and less disruptive AMR navigation with ROS 2," *International Journal of Control, Automation and Systems*, vol. 23, no. 12, 2025, doi: 10.1007/s12555-025-0558-8.

## [10] From issues to routes: A cooperative costmap with lifelong learning for Multi-AMR navigation

J. Chae, S. Lee, H. Seo, K.-J. Park. Journal of Industrial Information Integration, 2025, 48.

协同代价地图与终身学习, 区分持久与临时障碍并做预测性规划. 价值: 可借鉴其时间影响建模, 用于动态层与时间先验层.

IEEE: J. Chae, S. Lee, H. Seo, and K.-J. Park, "From issues to routes: A cooperative costmap with lifelong learning for multi-AMR navigation," *Journal of Industrial Information Integration*, vol. 48, 2025, doi: 10.1016/j.jii.2025.100941.

## [11] Online Robot Navigation and Manipulation with Distilled Vision-Language Models

K. Liu, X. Zheng, C. Wang, H. Wang, M. Liu, K. Tang. ICRA 2024, arXiv:2401.17083.

在 TX2 或 Xavier NX 等边缘设备上以蒸馏实现轻量推理. 价值: 针对 TX2/Xavier NX 的部署经验, 可用于 YOLO TensorRT 部署与算力分配.

IEEE: K. Liu, X. Zheng, C. Wang, H. Wang, M. Liu, and K. Tang, "Online robot navigation and manipulation with distilled vision-language models," in *Proc. 2024 IEEE International Conference on Robotics and Automation (ICRA)*, 2024, arXiv:2401.17083.

## [12] Implementation of Firmware Based on Real-Time Operating System for Small Size League Robot

A. Freiberger, M. R. O. A. Maximo, D. Loubach. SBR/WRE 2024, pp. 133-138.

在 STM32H753BI 上使用 FreeRTOS 增强时间可预测性, 管理电机控制与通信任务的优先级. 价值: 下位机 FreeRTOS 改造的直接参考.

IEEE: A. Freiberger, M. R. O. A. Maximo, and D. Loubach, "Implementation of firmware based on real-time operating system for small size league robot," in *Proc. 2024 Brazilian Symp. Robotics (SBR) and 2024 Workshop on Robotics in Education (WRE)*, 2024, pp. 133-138.

## [13] 复杂空间机器人自主测绘的现状与挑战

杨必胜, 李健平, 李清泉. 武汉大学学报 (信息科学版), 2026, 51(9): 1878-1890.

界定复杂空间机器人自主测绘的任务内涵, 指出几何建图与语义认知融合不足, 语义认知到探索决策的反馈机制尚未充分建立. 价值: 论文引言中 gap 判断的核心来源.

IEEE: B. Yang, J. Li, and Q. Li, "Autonomous robotic mapping for complex spaces: Progress, challenges and future perspectives," (in Chinese) *Geomatics and Information Science of Wuhan University*, vol. 51, no. 9, pp. 1878-1890, 2026, doi: 10.13203/j.whugis20260282.

## 核实说明

以下条目于 2026-12-02 通过出版社页面、IEEE Xplore 或 arXiv 核对标题、作者、出处与 DOI/arXiv 编号，均确认存在。本地 PDF 与编号的对应: RA1=[2], RA2=[4], RA3=[9], RA4=[11], RA5=[12]; 其余条目无本地 PDF，已完成联网核实。
