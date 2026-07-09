# 实现日志

本文用于记录项目每天的推进、验证方式、风险和后续任务。每次较大的代码或文档变更后，都应补充一条简短记录，方便写 PR 描述和最终报告。

## 2026-07-09

### 成员 A：Model 主线最小闭环

#### 已完成

- 新建顶层 [CMakeLists.txt](/C:/Users/Administrator/Desktop/project/CMakeLists.txt) 和 [code/CMakeLists.txt](/C:/Users/Administrator/Desktop/project/code/CMakeLists.txt)，把当前项目源码入口切到正式的 `code/` 目录。
- 新建 [code/common/Types.h](/C:/Users/Administrator/Desktop/project/code/common/Types.h) 和 [code/common/GameSnapshot.h](/C:/Users/Administrator/Desktop/project/code/common/GameSnapshot.h)，先冻结成员 A/B/C 共用的最小共享契约：
  - 基础向量、玩家 ID、游戏阶段、敌人类型、拾取物类型、玩家输入结构。
  - 玩家、敌人、子弹、拾取物、HUD、整局快照结构。
- 新建 [code/model/GameConfig.h](/C:/Users/Administrator/Desktop/project/code/model/GameConfig.h)、[code/model/GameModel.h](/C:/Users/Administrator/Desktop/project/code/model/GameModel.h) 和 [code/model/GameModel.cpp](/C:/Users/Administrator/Desktop/project/code/model/GameModel.cpp)，完成成员 A 当前阶段的纯 C++ 规则层最小实现：
  - 玩家移动与边界限制。
  - 按时间推进的 tick。
  - 自动瞄准射击与子弹生命周期。
  - 敌人追踪、接触伤害与无敌帧。
  - 经验掉落、拾取与升级。
  - 生存计时后切入 Boss 阶段。
  - 双人生存下 Boss 击败后切入 PvP。
  - PvP 胜负判定与只读快照同步。
- 新建 [code/tests/ModelTests.cpp](/C:/Users/Administrator/Desktop/project/code/tests/ModelTests.cpp)，补了 4 个可重复执行的模型测试，覆盖：
  - 玩家移动与边界限制。
  - 击杀敌人后掉落经验并升级。
  - 单人 Boss 阶段与胜利判定。
  - 双人 Boss 后 PvP 切换与胜负判定。

### 已完成

- 通读 `README.md`、`team_rule.md`、`docs/requirements.md`、`docs/environment.md`、`docs/environment-checklist.md`、`docs/dev-log.md` 和 `docs/SJ-26-notes.md`，重新梳理当前项目约束。
- 新增 `docs/team-assignment.md`，为三人小组制定了贴合当前两周计划的分工方案。
- 分工方案按 `Model`、`ViewModel/View`、`工程集成/文档/资源` 三个主责面拆分，并明确了阶段目标、接口边界和平台验证责任。
- 审查现有分工中的串行依赖，将 `docs/team-assignment.md` 重构为“共享契约优先 + 三条并行主线 + 显式依赖标记”的版本。
- 在分工文档中补充了强依赖/中依赖/弱依赖说明，并为 `ViewModel` 接真实 `Model`、双人同屏、Boss 后 PvP 等难拆任务增加了降依赖措施。

### 当前决策

- 当前成员 A 主线优先保证“无 Qt、无窗口也能完整推进规则和测试”，方便成员 B 先接快照、成员 C 先做工程装配。
- 共享契约先冻结字段名和语义，不急着把升级菜单、Buff 选择、资源路径等后续内容提前塞进 `common/`。
- 测试先使用自带轻量断言程序，避免当前阶段因为第三方测试框架选择阻塞主线；后续团队如果统一 `doctest`、`catch2` 或 `gtest`，可以再平滑替换。
- 三人分工优先围绕里程碑依赖安排，而不是平均拆功能点。
- 至少一人负责 Linux/WSL 构建与 Model 测试，至少一人负责 Windows GUI 构建与交互烟测。
- 文档、资源和最终演示整理由专人持续维护，不放到最后集中补。
- 为了尽量独立开发，优先冻结 `common/` 最小共享契约，再让 `Model`、`ViewModel/View`、`app/工程集成` 三条线并行推进。

### 下一步

- 继续补成员 A 侧的细化规则，例如多种敌人、更多掉落/成长、Boss 行为差异与更明确的 PvP 倒计时展示字段。
- 等成员 B 开始接入 ViewModel 时，可以直接消费当前快照结构，并围绕字段缺口再做小范围补充。
- 等成员 C 完成 Qt 程序骨架后，再把当前 `survival_model` 静态库接入 App 层装配。
- 由组内先确认最小共享契约，包括命令、快照结构、状态枚举和目录约定。
- 将 `docs/team-assignment.md` 中的“成员 A/B/C”替换为真实姓名。
- 按新的并行工作流先推进 `CMake + Qt + MVVM` 最小闭环。

### 验证

- 已执行 `cmake -S . -B build-member-a -G Ninja`。
- 已执行 `cmake --build build-member-a`。
- 已执行 `ctest --test-dir build-member-a --output-on-failure`，结果为 `1/1 tests passed`。
- 相关 Markdown 文件按 UTF-8 流程写入，后续需做编码检查。

## 2026-07-07

### 已完成

- 根据当前选题，将项目方向确定为 C++ GUI 单场景生存射击游戏，主方案为“时间生存 + 终局 Boss + 本地双人最终 PvP”。
- 明确课程重点：跨平台 CMake 工程、GUI 程序、MVVM 分层、团队协作。
- README 增加项目方向、推荐技术路线和两周里程碑。
- README 删除与当前 GUI 游戏目标无关的命令行、网络等通用说明，收束为项目入口文档。
- AGENTS.md 更新为当前 GUI 生存射击项目的 agent 工作规则，补充 Qt、MVVM、素材授权、验证和文档同步要求。
- 环境文档补充 GUI/Qt 技术路线和跨平台验证要求。
- 新增环境配置讨论清单，整理需要组员统一的工具链、Qt、vcpkg、测试框架、素材和跨平台验证事项。
- 新增需求与实现清单，记录功能范围、MVVM 职责、素材清单、中期/最终验收标准。
- README、需求文档、环境文档和环境讨论清单同步改为单场景时间生存方向，并在 README 中保留固定波次和纯无尽作为备选/进阶。
- README、需求文档、Agent 规则和环境讨论清单补充本地双人目标，以及 Boss 后进入最终 PvP 的预期展示方案。
- README 增加仓库结构说明，补充顶层文件和目录的作用，并建议后续在子目录内维护小型 README。
- 建立实现日志文档。

### 当前决策

- 优先使用 Qt 6 Widgets 作为 GUI 框架。
- 构建系统继续使用 CMake，生成器推荐 Ninja Multi-Config。
- 依赖管理优先走 vcpkg manifest。
- 游戏实现优先保证一局可玩闭环：开始、移动、刷怪、战斗、成长、Boss/最终阶段、胜利或失败、重开；预期完整版再展示本地双人生存和 Boss 后 PvP。

### 待确认

- 项目正式名称。
- Windows 侧使用 Visual Studio 还是 MinGW-w64。
- Qt 采用 vcpkg 安装还是 Qt 官方安装器。
- 小组成员分工：Model/ViewModel/View/素材与文档/跨平台验证。
- 双人输入默认按键和 Boss 后 PvP 胜负规则。

### 下一步

- 创建最小 CMake + vcpkg + Qt 工程骨架。
- 建立 `app/common/model/viewmodel/view` 的最小源码结构。
- 完成一个能打开窗口并通过 ViewModel 更新玩家位置的 Demo。

### 验证

- 本次仅修改文档，未运行 CMake 构建。
