# 参考文献

按 `design.md` 首次出现编号排列.

## [1] 面向动态环境的巡检机器人轻量级语义视觉 SLAM 框架

H. Yu, Y. Li, L. Xiao, and J. Zhou, "A lightweight semantic visual simultaneous localization and mapping framework for inspection robots in dynamic environments," *Journal of Electronics & Information Technology*, vol. 47, no. 10, pp. 3979-3992, 2025, doi: 10.11999/JEIT250301.

- 方法: 在 ORB-SLAM3 跟踪线程中集成轻量语义分割网络 DHSR-YOLOSeg, 该网络基于 YOLOv11n-seg, 引入 DyCANet, DynamicConv 与 RSCS Head, 并使用语义掩码剔除动态特征点.
- 实验: 在 COCO 与 KITTI 上, 与 Mask R-CNN, YOLOv5n-seg, YOLOv8n-seg, YOLOv11n-seg, DynaSLAM 与 DS-SLAM 对比.
- 指标: 参数量, GFLOPs, mAP50, 推理帧率, 轨迹 RMSE 与每帧处理时间.
- 关键数值: 参数量 1.45M, 较 YOLOv11n-seg 降低 48.9%; GFLOPs 4.49; mAP50 0.51; KITTI 帧率 60.19 FPS; 平均 RMSE 较 ORB-SLAM3 降低 8.78%; 每帧处理时间 48.86 ms.
- 结论: 语义分割剔除动态特征点的机制与轻量化设计可作为动态障碍处理与模型选型的参考; 实验平台为桌面 GPU, 结论不能直接外推至 TX2 NX.

## [2] Build Once, Monitor Continuously: Persistent Semantic Mapping via Autonomous Exploration and Open-Vocabulary Object Updates

S. H. Allu, I. Kadosh, T. Summers, and Y. Xiang, "Build once, monitor continuously: Persistent semantic mapping via autonomous exploration and open-vocabulary object updates," in *Proc. IROS 2026 WORLDS Workshop*, 2026, arXiv:2409.15493.

- 方法: 两阶段系统. 第一阶段使用带动态搜索窗口的前沿探索 (DWFE) 与 GMapping 构建 2D 占据栅格; 第二阶段在已建图上使用 AMCL 重定位, 以开放词汇检测 GroundingDINO 与可提示分割 MobileSAM 构建语义物体图, 并按类别与距离关联规则更新语义层.
- 实验: Fetch 机器人, LiDAR 与 RGB-D 相机, RTX 4090 笔记本; 环境 A 为 93m x 90m, 含 18 条走廊, 遍历 800m; 环境 B 为 9m x 13m.
- 指标: 逐类 TP, FP, FN 与 precision, recall, F1; 相同输入速率下的物体吞吐.
- 关键数值: 环境 A 探索 2250 poses, 历时 150min, 重访 35min; 环境 B 212 poses, 历时 4min, 重访 2min; F1 约 0.75 至 1.0; 与 Khronos 对比, 21 FPS 时为 86 对 87, 30 FPS 时为 79 对 3.
- 结论: 几何建图一次与语义层轻量更新分离的结构对应持续巡检语义更新; 其关联阈值 0.7m 与检测阈值 0.75 可作为参数起点; 其纯几何前沿探索可作为语义增强探索的对照基线.

## [3] SlideSLAM: Sparse, Lightweight, Decentralized Metric-Semantic SLAM for Multirobot Navigation

X. Liu, J. Lei, A. Prabhu, Y. Tao, I. Spasojevic, P. Chaudhari, N. Atanasov, and V. Kumar, "SlideSLAM: Sparse, lightweight, decentralized metric-semantic SLAM for multirobot navigation," *IEEE Transactions on Robotics*, vol. 41, pp. 6529-6548, 2025, doi: 10.1109/TRO.2025.3629786. arXiv:2406.17249.

- 方法: 去中心化度量-语义 SLAM; 数据驱动前端执行实例分割, 后端联合优化轨迹与物体地标; 使用语义信息实现 place recognition 与回环检测.
- 实验: 室内外环境, 三类空中与地面平台, 公开数据集.
- 指标: 轨迹与地标优化精度, 运行时, 通信量.
- 关键数值: 稀疏表示使超过 1km 范围建图的运行时与通信量可控; 具体表格数值未记录.
- 结论: 稀疏物体级语义表示可降低语义地图维护开销; 该工作将语义信息用于位姿与回环, 与语义驱动探索的用途不同, 可作为语义地图表示方式的参考.

## [4] Understanding while Exploring: Semantics-driven Active Mapping

L. Chen, H. Zhan, H. Yin, Y. Xu, and P. Mordohai, "Understanding while exploring: Semantics-driven active mapping," in *Advances in Neural Information Processing Systems (NeurIPS)*, 2025, arXiv:2506.00225.

- 方法: 基于 3D Gaussian Splatting 的主动语义建图; 同时量化几何不确定性与语义不确定性; 使用稀疏语义表示 (top-k 概率) 控制内存; 以信息量预测选择视角.
- 实验: Habitat 仿真; Replica, ReplicaSLAM 与 MP3D; OneFormer 分割; Replica 2000 步, MP3D 5000 步; 2 块 RTX A6000.
- 指标: mIoU, Top-1, Top-3, mAP, F1; 几何 Accuracy 与 Completeness; 渲染 PSNR, SSIM, LPIPS 与 Depth L1.
- 关键数值: 在无真值标签且仅用 1/3 图像训练的条件下, 语义指标与全监督基线相当; 具体数值见原文表 1.
- 结论: 预测信息量的思想可简化为语义信息增益评分; 3D Gaussian Splatting 表示需要大显存, 不适用于 TX2 NX, 仅评分机制具有参考价值.

## [5] SeGuE: Semantic Guided Exploration for Mobile Robots

C. Simons, A. Samanta, A. K. Roy-Chowdhury, and K. Karydis, "SeGuE: Semantic guided exploration for mobile robots," in *Proc. 2025 IEEE 21st International Conference on Automation Science and Engineering (CASE)*, 2025, pp. 2254-2259, doi: 10.1109/CASE58245.2025.11163756. arXiv:2504.03629.

- 方法: 下一最佳视角语义探索; 使用语义特征的预测熵与归一化项构造评分 $s(x)=H(g(x))/H(\mathcal{U}(M))$, 结合可见性掩码与特征收敛跟踪; 采用均匀与重要性两种位姿采样.
- 实验: Gazebo 仿真 (Clearpath Jackal) 与校园食堂实机; RGB 相机与 3D LiDAR.
- 指标: 语义地图覆盖率, 平均熵; 与前沿探索, RRG-NBV 与 No Score 基线对比.
- 关键数值: 仿真覆盖率 0.938 (Small House) 与 0.940 (Bookstore), 平均熵 0.673 与 0.723; 实机覆盖率 0.735, 平均熵 1.753.
- 结论: 语义评分公式与覆盖率, 平均熵指标可直接借用, 是语义增强探索的相近参照; 其计算平台算力高于 TX2 NX, 需要评估实时性.

## [6] SEA: Semantic Map Prediction for Active Exploration of Uncertain Areas

H. Ding, X. Liang, Y. Fang, Y. Wu, J. Shi, J. Huo, W. Li, J. Wu, Y.-K. Lai, and Y. Gao, "SEA: Semantic map prediction for active exploration of uncertain areas," arXiv:2510.19766, 2025. [Online]. Available: <https://arxiv.org/abs/2510.19766>

- 方法: 语义地图预测与分层强化学习 (SAC) 探索; 进行局部地图补全与置信度估计, 以预测与实际的差异引导探索.
- 实验: Habitat 与 MP3D; 500 步; 与 SemExp, Impact, EE, SSCNav 与 ARiADNE 对比.
- 指标: CovP, ASCP, CovC, ASCC, 单位为 $m^2$.
- 关键数值: CovP 111.74, ASCP 49.53, CovC 117.14, ASCC 53.99.
- 结论: 预测不确定区域的思想可用规则或信息增益替代强化学习实现; 其 ASC 类指标可作为探索覆盖度评价的参考.

## [7] An Adaptive Inspection Planning Approach Towards Routine Monitoring in Uncertain Environments

V. Kottayam Viswanathan, Y. Bai, S. Fredriksson, S. Satpute, C. Kanellakis, and G. Nikolakopoulos, "An adaptive inspection planning approach towards routine monitoring in uncertain environments," in *Proc. IEEE International Conference on Robotics and Automation (ICRA)*, 2026, doi: 10.1109/ICRA57385.2026.11696359. arXiv:2510.24554.

- 方法: 分层巡检框架; 基于历史地图生成全局视点计划; 使用实时点云进行局部视点重规划; 以 Fréchet 距离度量全局路径与局部路径偏差, 超过阈值 $\Gamma_t$ 时触发重规划; 使用 SA-TSP 对视点排序.
- 实验: 真实地下矿山; Boston Dynamics Spot 机器人, Orbbec Gemini2XL 与 Ouster OS-0 传感器; Intel NUC 计算平台, ROS Noetic; Voxblox 建图.
- 指标: 视点效用 (表面入射角余弦均值), 路径偏差 RMSE, 任务完成时间.
- 关键数值: 视点效用平均 0.71; 任务耗时 30 s; 阈值 $\Gamma_t=0.5$; 路径偏差后 15 s 内恢复.
- 结论: 全局计划加局部重规划的结构与 Fréchet 偏差判据可用于任务队列可达性重评估; 该场景基于已知先验地图, 与未知环境中的边探索边规划构成差异.

## [8] Time-bounded planning with uncertain task duration distributions

M. Staniaszek, L. Brudermüller, Y. You, R. Bhattacharyya, B. Lacerda, and N. Hawes, "Time-bounded planning with uncertain task duration distributions," *Robotics and Autonomous Systems*, vol. 186, p. 104926, 2025, doi: 10.1016/j.robot.2025.104926.

- 方法: 将带时间约束且任务时长不确定的规划建模为离散时间 MDP; 使用 TSP 解作为约束导航以降低状态空间; 在模型中考虑任务上下文对耗时的影响.
- 实验: 真实环境地图; UV 消毒与清洁两个任务域; 四足机器人模拟巡检.
- 指标: 任务收益; 与规则基线和忽略上下文模型的对比.
- 关键数值: 学习策略优于规则基线与不考虑上下文的模型; 具体数值未记录.
- 结论: 任务时长不确定性建模可用于任务队列的优先级与重试策略; 规则近似可在不引入完整 MDP 的前提下满足需求.

## [9] Time-aware Costmap for Smoother and Less Disruptive AMR Navigation With ROS 2

J. Chae, H. Seo, S. Lee, and K.-J. Park, "Time-aware costmap for smoother and less disruptive AMR navigation with ROS 2," *International Journal of Control, Automation and Systems*, vol. 23, no. 12, 2025, doi: 10.1007/s12555-025-0558-8.

- 方法: 将动态障碍频繁占据的区域以自定义图层插件的形式集成进全局代价地图; 按时间窗激活或停用图层; 累计 N 次检测后分配代价.
- 实验: Gazebo 仿真, Ubuntu 22.04 与 ROS 2 Humble; TurtleBot3 Waffle 与 LDS-01 2D LiDAR (5 Hz); 场地 12m x 9m; DeliveryRobot 速度 0.1 m/s, AMR 速度 0.33 m/s; 基线为 Nav2 加 NavFn 与 DWB; 重复 30 次.
- 指标: 曲率, jerk, 碰撞风险, 吞吐.
- 关键数值: 曲率尖峰显著减少; 吞吐下降约 20%, 反映平滑绕行的代价.
- 结论: 该工作可作为时间先验层的直接实现参考; 仅使用 2D LiDAR 与 ROS 2 插件的配置与目标栈一致; 吞吐下降提示时间先验层需要与任务效率权衡.

## [10] From issues to routes: A cooperative costmap with lifelong learning for Multi-AMR navigation

J. Chae, S. Lee, H. Seo, and K.-J. Park, "From issues to routes: A cooperative costmap with lifelong learning for multi-AMR navigation," *Journal of Industrial Information Integration*, vol. 48, 2025, doi: 10.1016/j.jii.2025.100941.

- 方法: 多 AMR 协同代价地图与终身学习; 借用社会网络议题传播模型建模障碍的时间影响; 以 ROS 2 插件实现.
- 实验: 仿真场地 25.9m x 41.6m, ROS 2 Humble, 多台 DeliveryRobot; 与 ROS 2 导航栈对比.
- 指标: 任务吞吐, 平均行驶时间.
- 关键数值: 吞吐提升最高 18.0%, 平均行驶时间减少最高 30.1%.
- 结论: 区分持久障碍与临时障碍并进行预测性规划的思路可用于动态层与时间先验层; 多机协同不在当前系统范围内.

## [11] Online Robot Navigation and Manipulation with Distilled Vision-Language Models

K. Liu, X. Zheng, C. Wang, H. Wang, M. Liu, and K. Tang, "Online robot navigation and manipulation with distilled vision-language models," in *Proc. 2024 IEEE International Conference on Robotics and Automation (ICRA)*, 2024, arXiv:2401.17083.

- 方法: 开放词汇检测与分割; 使用 CLIP 检测头修正 SAM 的过分割; 将教师模型 ViT-base-patch32 蒸馏到学生网络 ResNet-50; 使用 trimming 压缩.
- 实验: Youtube-VIS 1920x1080; 在 3090, 2080Ti, Orin 与 Xavier NX 上推理; 校园导航 rosbag 1280x720.
- 指标: Mask AP, Box AP, 单帧推理时延.
- 关键数值: Mask AP 55.8% (trimming) 与 62.5% (仅蒸馏), 对比 YOLO-Edge 48.8%; Xavier NX 单帧约 151 至 157 ms; 原模型因显存限制无法在 TX2 运行.
- 结论: 大型视觉语言模型在 TX2 上不可行, 支持使用 YOLOv8n 或 YOLOv11n 而非视觉语言模型的选型; 蒸馏可作为后续模型压缩选项.

## [12] Implementation of Firmware Based on Real-Time Operating System for Small Size League Robot

A. Freiberger, M. R. O. A. Maximo, and D. Loubach, "Implementation of firmware based on real-time operating system for small size league robot," in *Proc. 2024 Brazilian Symp. Robotics (SBR) and 2024 Workshop on Robotics in Education (WRE)*, 2024, pp. 133-138.

- 方法: 在 STM32H753BI 上使用 FreeRTOS, CMSIS V2, 抢占式调度, 1 ms tick, 固定优先级与 8 个任务; PI 速度环在编码器反馈下为 1 kHz, 在霍尔反馈下为 200 Hz; 踢球放电 4 ms, 冷却 2.5 至 3 s.
- 实验: 台架测试与 RoboCup 2024 比赛.
- 指标: 任务执行时间, 控制周期确定性, 系统可靠性.
- 关键数值: 电机控制频率 200 Hz 或 1 kHz; 无线接收 60 Hz 中断; update 0.5 Hz; 1 ms tick.
- 结论: 任务划分, 优先级与固定采样率的组织方式可迁移至 STM32F746; 其 1 kHz 控制环与刚性截止时间的表述可作为实时性指标参照.

## [13] 复杂空间机器人自主测绘的现状与挑战

B. Yang, J. Li, and Q. Li, "Autonomous robotic mapping for complex spaces: Progress, challenges and future perspectives," (in Chinese) *Geomatics and Information Science of Wuhan University*, vol. 51, no. 9, pp. 1878-1890, 2026, doi: 10.13203/j.whugis20260282.

- 方法: 综述研究; 构建高质量三维观测, 空间与语义地图构建, 认知反馈决策的闭环体系; 从观测质量控制, 建图与语义认知, 协同驱动探索三方面梳理.
- 结论: 语义理解多作为地图标注, 尚未有效反馈至探索决策与任务级路径规划; 几何建图与语义认知融合不足.
- 价值: 该综述指出语义反馈探索的缺口, 可作为研究空白判断与创新点定位的依据.
