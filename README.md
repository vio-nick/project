# C++ GUI 肉鸽动作游戏课程项目

项目仓库：[https://github.com/vio-nick/project.git](https://github.com/vio-nick/project.git)

本仓库用于课程项目协作。项目主题暂定为一个 C++ GUI 游戏：参考《元气骑士》和《以撒的结合》的房间制肉鸽动作打怪游戏，强调局内成长、随机房间、实时移动/射击/碰撞，以及按 MVVM 架构组织代码。

当前阶段的目标不是一次性做完整商业游戏，而是在 2 周内完成一个可验收的课程项目 MVP：中期验收展示基础框架、窗口、角色控制、敌人和碰撞；最终验收展示完整一局的核心循环、局内成长、资源加载和跨平台构建说明。

详细需求、任务拆分和验收标准见 [docs/requirements.md](docs/requirements.md)。实现过程记录见 [docs/dev-log.md](docs/dev-log.md)。

## 当前项目方向

- 程序类型：GUI 桌面程序。
- 游戏类型：俯视角房间制肉鸽动作游戏。
- 架构要求：MVVM，View 只处理窗口、输入和绘制；ViewModel 暴露可绘制状态、命令和通知；Model 处理核心游戏规则和状态。
- 目标平台：Windows 和 Linux/WSL 都要考虑，最终至少完成一次双平台构建/运行记录。
- 推荐 GUI 技术路线：Qt 6 Widgets + `QPainter`/`QGraphicsView`，使用 CMake 组织工程。Qt 对跨平台 GUI、事件循环、定时器、资源系统和 MVVM 风格绑定更友好；如果团队发现安装成本过高，再评估 FLTK 降级方案。
- 包管理：优先使用 vcpkg manifest 管理第三方依赖；Qt 可优先尝试 vcpkg，必要时记录 Qt 官方安装器方案。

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
| 2026-07-10 | 核心玩法雏形 | 玩家移动/射击、敌人移动、子弹与碰撞、生命值和失败条件 |
| 2026-07-11 | 中期验收 | 可运行 Demo：一个房间、角色控制、敌人、碰撞、基本 UI；展示 MVVM 目录和依赖方向 |
| 2026-07-12 至 2026-07-13 | 关卡与资源 | 房间切换、地图/墙体/障碍、资源加载、基础美术替换占位图 |
| 2026-07-14 至 2026-07-15 | 局内成长 | 掉落、升级/增益选择、武器或属性变化、简单随机性 |
| 2026-07-16 | 测试与稳定 | Model 层单元测试或烟测；修复崩溃、黑屏、资源缺失、边界碰撞问题 |
| 2026-07-17 | 打包与演示准备 | Release 构建、演示脚本、截图/录屏、已知限制记录 |
| 2026-07-18 至 2026-07-19 | 最终验收 | 完成一局可玩流程：开始、战斗、成长、通关/失败、重开；补齐文档和双平台验证记录 |

## 需要小组一起决定

- 项目名称和最终美术风格：例如像素风、简化几何风或手绘风。
- Windows 侧工具链：Visual Studio 还是 MinGW-w64。
- GUI 库：优先 Qt；若安装/构建成本超出进度，再评估 FLTK 备选方案。
- Git 平台和协作流程：GitHub、Gitee、GitLab，以及分支/PR 规则。
- 是否使用音效、背景音乐，以及素材来源和授权记录方式。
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
