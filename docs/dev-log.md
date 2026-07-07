# 实现日志

本文用于记录项目每天的推进、验证方式、风险和后续任务。每次较大的代码或文档变更后，都应补充一条简短记录，方便写 PR 描述和最终报告。

## 2026-07-07

### 已完成

- 根据当前选题，将项目方向确定为 C++ GUI 房间制肉鸽动作游戏。
- 明确课程重点：跨平台 CMake 工程、GUI 程序、MVVM 分层、团队协作。
- README 增加项目方向、推荐技术路线和两周里程碑。
- README 删除与当前 GUI 游戏目标无关的命令行、网络等通用说明，收束为项目入口文档。
- AGENTS.md 更新为当前 GUI 肉鸽项目的 agent 工作规则，补充 Qt、MVVM、素材授权、验证和文档同步要求。
- 环境文档补充 GUI/Qt 技术路线和跨平台验证要求。
- 新增需求与实现清单，记录功能范围、MVVM 职责、素材清单、中期/最终验收标准。
- 建立实现日志文档。

### 当前决策

- 优先使用 Qt 6 Widgets 作为 GUI 框架。
- 构建系统继续使用 CMake，生成器推荐 Ninja Multi-Config。
- 依赖管理优先走 vcpkg manifest。
- 游戏实现优先保证一局可玩闭环，再扩展敌人、成长和素材。

### 待确认

- 项目正式名称。
- Windows 侧使用 Visual Studio 还是 MinGW-w64。
- Qt 采用 vcpkg 安装还是 Qt 官方安装器。
- 小组成员分工：Model/ViewModel/View/素材与文档/跨平台验证。

### 下一步

- 创建最小 CMake + vcpkg + Qt 工程骨架。
- 建立 `app/common/model/viewmodel/view` 的最小源码结构。
- 完成一个能打开窗口并通过 ViewModel 更新玩家位置的 Demo。

### 验证

- 本次仅修改文档，未运行 CMake 构建。
