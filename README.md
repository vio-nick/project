# C++ GUI 生存射击游戏课程项目

项目仓库：[https://github.com/vio-nick/project.git](https://github.com/vio-nick/project.git)

本仓库用于课程项目协作。项目主题暂定为一个 C++ GUI 游戏：参考《Vampire Survivors》的单场景生存射击体验，采用“时间生存 + 双人协作抗 Boss + 背刺反转终局”的轻量方案，强调实时移动、非对称双人输入、敌人刷怪、碰撞、局内成长，以及按 MVVM 架构组织代码。

当前阶段的目标不是一次性做完整商业游戏，而是在 2 周内完成一个可验收的课程项目 MVP：中期验收展示基础框架、窗口、角色控制、敌人刷怪和碰撞；最终验收展示完整一局的核心循环、局内成长、Boss/胜利条件、资源加载和跨平台构建说明。预期完整版目标是在双人协作击败 Boss 后，切入“P1 背刺并化身 Boss、P2 单人收尾”的反转终局。

详细需求、任务拆分和验收标准见 [docs/requirements.md](docs/requirements.md)。实现过程记录见 [docs/dev-log.md](docs/dev-log.md)。

## 当前项目方向

- 程序类型：GUI 桌面程序。
- 游戏类型：俯视角单场景时间生存射击游戏，预期支持本地双人与 Boss 战后的非对称反转终局。
- 架构要求：MVVM，View 只处理窗口、输入和绘制；ViewModel 暴露可绘制状态、命令和通知；Model 处理核心游戏规则和状态。
- 目标平台：Windows 和 Linux/WSL 都要考虑，最终至少完成一次双平台构建/运行记录。
- 推荐 GUI 技术路线：Qt 6 Widgets + `QPainter`/`QGraphicsView`，使用 CMake 组织工程。Qt 对跨平台 GUI、事件循环、定时器、资源系统和 MVVM 风格绑定更友好；如果团队发现安装成本过高，再评估 FLTK 降级方案。
- 包管理：优先使用 vcpkg manifest 管理第三方依赖；Qt 可优先尝试 vcpkg，必要时记录 Qt 官方安装器方案。

## 仓库结构

当前仓库里已有的顶层文件和目录，职责大致如下：

- `README.md`：项目入口，说明当前方向、玩法范围、里程碑和仓库结构。
- `AGENTS.md`：给自动化协作者看的工作规则，统一项目方向、文档同步和验证要求。
- `team_rule.md`：团队协作规则，说明分支、提交、PR 和发布前检查。
- `docs/`：项目文档目录，放需求、环境、日志、讨论清单和课程笔记。
- `scripts/`：本地辅助脚本，目前主要是 `vcpkg-vars.sh`，用于加载开发环境。
- `Slides/`：课程课件和示例源码参考，不作为项目主源码。

如果后续开始加入正式源码，建议把主要实现放进 `code/`，并按职责继续拆成 `app/`、`common/`、`model/`、`viewmodel/`、`view/`、`assets/`、`tests/`。当某个子目录内容变多时，也可以在该目录下再放一个小 `README.md`，专门说明目录职责和文件关系。

## 玩法范围

主方案采用“单场景时间生存 + 双人协作抗 Boss + 背刺反转终局”：

- 玩家在一个固定或轻量滚动的场景中移动，尽量躲避敌人；基础版本先支持单人，完整版目标支持本地双人。
- 敌人随时间持续刷出，数值和刷怪频率按时间函数逐步提高。
- `P1` 使用 `WASD` 控制移动，前期定位为助战者，子弹保持自动追踪，且不会因拾取经验球而升级。
- `P2` 使用方向键移动，并通过鼠标控制子弹或技能朝向；`P2` 是前期唯一的主成长角色，负责吃经验、升级和构筑输出。
- 敌人死亡掉落经验或能量，前期成长主要作用于 `P2`；`P1` 可以参与战斗，但不进入正常升级循环。
- 生存到指定时间后出现 Boss，两名玩家共同击败 Boss 后，游戏切入反转阶段：`P1` 化身为由玩家操控的终局 Boss，`P2` 继续以幸存者身份完成收尾战斗。
- `P1` 的 Boss 形态可使用独立技能键触发弹幕、天降火球、召唤小兵等技能；具体键位会在实现阶段统一冻结。
- `P2` 击败 Boss 化的 `P1` 则通关，`P2` 在终局阶段死亡则失败；玩家可以暂停和重开。

## 当前控制方案

- `P1`：`WASD`
- `P2`：方向键移动，鼠标控制射击方向
- 全局：保留暂停、重开等通用按键
- `P1` 终局 Boss 形态：使用单独技能键组释放专属技能

备选或进阶方向：

- 固定波次生存：把时间函数改成明确的第 1/2/3 波敌人配置，验收更直观，适合作为主方案的保守替代。
- 纯无尽生存：去掉终局 Boss，持续按时间提高敌人与道具数值，适合作为最终版本后的进阶模式或加分内容。
- 反转终局扩展：如果背刺 Boss 阶段来不及完整打磨，可先保留双人生存、Boss 协作和转阶段演出，把 Boss 技能细节作为演示后的后续计划。

## 当前环境准备

根据课件 `Slides/SJ-26-1.pdf` 和 `Slides/SJ-26-2.pdf`，并结合当前 GUI 游戏主题，基础环境建议如下：

- 操作系统：Windows 和 Linux 两个平台都要考虑，当前 Linux 侧使用 WSL Ubuntu。
- 构建工具：CMake。
- 编译器：Linux 侧 `g++`，Windows 侧可选 Visual Studio 或 MinGW-w64。
- 构建生成器：推荐 `Ninja Multi-Config`，方便统一 Debug/Release 构建。
- 包管理：优先使用 `vcpkg`，后续通过 `vcpkg.json` 固定项目依赖。
- 版本控制：使用 Git，远程平台可在 GitHub、Gitee、GitLab 中选择。
- GUI 库：推荐 Qt 6；课程示例中的 FLTK 可作为轻量备选。

uroncha 的 Linux/WSL 环境已经配置了基础工具，详情见 [docs/environment.md](docs/environment.md)。进入开发环境时执行：

```sh
. scripts/vcpkg-vars.sh
```

注意：`vcpkg`、构建目录、IDE 缓存、下载的二进制工具不提交到 Git。仓库里只提交脚本、说明、CMake 配置、源码和项目依赖声明。

## 快速编译运行

如果只是想先把项目在本机跑起来，优先参考这里；更完整的环境说明见 [docs/environment.md](docs/environment.md)。

截至 2026-07-11，已经在 Windows 上实际验证通过的一套组合是：

- Qt：`Qt 6.8.3`
- 编译器：`MinGW 13.1.0 (Qt 官方配套工具链)`
- 生成器：`Ninja Multi-Config`
- CMake：`4.3.2`

### Windows 首次安装 Qt 6

如果本机还没有可用的 Qt 6，可以在 PowerShell 中执行：

```powershell
winget install --id miurahr.aqtinstall -e
aqt install-qt windows desktop 6.8.3 win64_mingw --outputdir C:\Qt
aqt install-tool windows desktop tools_mingw1310 qt.tools.win64_mingw1310 --outputdir C:\Qt
```

安装完成后，Qt 默认位于：

- `C:\Qt\6.8.3\mingw_64`
- `C:\Qt\Tools\mingw1310_64`

### Windows 配置与编译

在项目根目录执行：

```powershell
cmake -S . -B build-qt6-mingw1310 -G "Ninja Multi-Config" `
  -DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\mingw_64 `
  -DCMAKE_IGNORE_PREFIX_PATH=D:\anaconda3\Library `
  -DCMAKE_CXX_COMPILER=C:\Qt\Tools\mingw1310_64\bin\g++.exe

cmake --build build-qt6-mingw1310 --config Debug
```

如果你的 Qt 不在 `C:\Qt`，把上面的路径替换成你自己的安装位置即可。`CMAKE_IGNORE_PREFIX_PATH` 这一项是为了避免误连到机器上已有的 Qt 5，例如 Anaconda 自带的 Qt。

### Windows 运行

先把 Qt 和 MinGW 运行库加入当前终端的 `PATH`，再启动程序：

```powershell
$env:Path='C:\Qt\6.8.3\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;' + $env:Path
.\build-qt6-mingw1310\code\Debug\survival_view_demo.exe
```

### Windows 验证

可执行目标和测试目标如下：

- GUI Demo：`survival_view_demo`
- Model 测试：`survival_model_tests`
- ViewModel 测试：`survival_viewmodel_tests`

验证命令：

```powershell
$env:Path='C:\Qt\6.8.3\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;' + $env:Path
ctest --test-dir build-qt6-mingw1310 -C Debug --output-on-failure
.\build-qt6-mingw1310\code\Debug\survival_view_demo.exe --smoke
```

### Linux / WSL 说明

仓库中的 `scripts/vcpkg-vars.sh` 仍然是 Linux / WSL 侧的环境入口：

```sh
. scripts/vcpkg-vars.sh
cmake -S . -B build -G "Ninja Multi-Config"
cmake --build build --config Debug
```

截至 2026-07-14，本项目已完成 Windows + Qt 6 与 WSL + Qt 6 两套验证。当前 WSL 使用 Ubuntu 系统 Qt 6.4.2（CMake 包入口为 `/usr/lib/x86_64-linux-gnu/cmake/Qt6`），Debug/Release 均构建成功，两种配置下均通过 `3/3` CTest，Debug GUI smoke 也已通过 WSLg 实际启动并正常退出。

## Windows/Linux 覆盖策略

不需要一开始每个组员都完整配置 Windows 和 Linux 两套环境。比较实际的安排是：

- 第一阶段：每个人先有一套稳定可开发的环境即可。例如当前可以先用 WSL Ubuntu 做 CMake/vcpkg/C++ 主逻辑开发。
- 第二阶段：围绕 GUI 游戏补齐 Qt、图像资源加载、测试框架等专项环境。
- 第三阶段：交付前至少在 Windows 和 Linux 两个平台各构建、运行一次，确认跨平台没有问题。

最省力的分工是：小组内有人负责 Linux/WSL 环境，有人负责 Windows 环境，项目通过 CMake 和 vcpkg 保持两边的构建方式一致。

## 两周里程碑

以下日期按当前日期 2026-07-07 推算；如果老师实际验收时间有调整，以课程通知为准。

| 日期 | 阶段目标 | 可验收结果 |
| --- | --- | --- |
| 2026-07-07 | 定题与文档收口 | README、需求清单、实现日志完成；确定 GUI + MVVM + Qt 优先路线 |
| 2026-07-08 | 工程骨架 | CMake、vcpkg、基础目录、空窗口或最小 Qt 程序；补充实际构建命令 |
| 2026-07-09 | MVVM 最小闭环 | Model/ViewModel/View/App 分层建立；角色位置、输入命令、状态通知能跑通 |
| 2026-07-10 | 核心玩法雏形 | 玩家移动/攻击、敌人追踪、子弹与碰撞、生命值和失败条件 |
| 2026-07-11 | 中期验收 | 可运行 Demo：单场景、角色控制、敌人刷怪、碰撞、基本 UI；展示 MVVM 目录和依赖方向 |
| 2026-07-12 至 2026-07-13 | 生存循环与资源 | 时间计时、难度增长、经验掉落、资源加载、基础美术替换占位图 |
| 2026-07-14 至 2026-07-15 | 局内成长与终局 | 升级/增益选择、武器或属性变化、Boss 或最终生存阶段；开始接入第二玩家与反转终局 |
| 2026-07-16 | 测试与稳定 | Model 层单元测试或烟测；修复崩溃、黑屏、资源缺失、边界碰撞问题 |
| 2026-07-17 | 打包与演示准备 | Release 构建、演示脚本、截图/录屏、已知限制记录；若进度允许补齐 Boss 后反转终局与 Boss 技能 |
| 2026-07-18 至 2026-07-19 | 最终验收 | 完成一局可玩流程：开始、战斗、成长、Boss、反转终局、通关/失败、重开；预期展示本地双人和背刺 Boss 收尾战；补齐文档和双平台验证记录 |

## 需要小组一起决定

- 项目名称和最终美术风格：例如像素风、简化几何风或手绘风。
- Windows 侧工具链：Visual Studio 还是 MinGW-w64。
- GUI 库：优先 Qt；若安装/构建成本超出进度，再评估 FLTK 备选方案。
- Git 平台和协作流程：GitHub、Gitee、GitLab，以及分支/PR 规则。
- 是否使用音效、背景音乐，以及素材来源和授权记录方式。
- 非对称双人按键方案：`P1` 使用 `WASD`，`P2` 使用方向键和鼠标；是否还需要为 `P2` 增加键盘后备瞄准方案。
- `P1` 背刺后 Boss 形态的技能组合与默认键位：例如弹幕、火球、召唤的实际技能数量、冷却和键位分配。
- 反转终局的胜负与演出节奏：`P2` 是否需要带着前期成长属性进入收尾战，以及转阶段时是否清场、回血或重置位置。
- 是否统一代码目录结构，例如 `code/` 下按 `app`、`common`、`model`、`viewmodel`、`view`、`assets`、`tests` 分组。

## 可能涉及授权的软件

- Visual Studio Professional/Enterprise：可先查学校是否提供授权；Community 版本在很多学生/开源场景可用。
- Qt 商业版：开源版有 LGPL/GPL 约束，商业版付费；如果项目要闭源或分发，需要提前确认。
- JetBrains CLion：通常有学生授权。
- Windows 11 / Windows Server 2022：如果需要完整 Windows 测试环境，可以查看学校授权。

## 下一步

建议按下面顺序推进：

- 确认 Qt 6 安装方式和 Windows 侧工具链。
- 建立 `CMakeLists.txt`、`vcpkg.json` 和最小 Qt 窗口。
- 搭建 MVVM 最小闭环，先跑通玩家位置更新和绘制。
- 在 [docs/dev-log.md](docs/dev-log.md) 中持续记录每天完成内容、验证方式和风险。
