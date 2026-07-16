# C++ GUI 生存射击游戏课程项目

一个基于 Qt 6 Widgets 与 C++20 实现的本地双人生存射击游戏课程项目。游戏采用单场景俯视角玩法：两名玩家先协作抵御敌人并击败 Boss，随后经历 P1 背刺、P1 化身终局 Boss、P2 单人收尾的反转结局。

仓库地址：[vio-nick/project](https://github.com/vio-nick/project)

## 当前状态

当前代码已经具备可完整游玩的闭环：

- 单场景双人移动、瞄准、射击、碰撞、生命与失败判定。
- 两种普通敌人、时间递增刷怪、可破坏障碍物与经验球。
- P2 升级成长：伤害、射速或移动速度提升。
- 协作 Boss 的远程攻击、扇形弹幕与冲锋。
- Boss 击败后的逐句背刺对话；`Space` 或 `Enter` 推进每句话。
- P1 终局 Boss 的弹幕、冲锋、召唤小兵技能，以及 P2 胜利或失败结算。
- Qt 资源加载、HUD、阶段提示、暂停、重开与可重复自动化测试。

项目范围刻意保持为单机本地同屏，不包含联网、账号、排行榜或地图编辑器。

## 游戏流程

```text
双人协作生存
  -> 时间到达后出现协作 Boss
  -> 击败 Boss，场景定格并播放 P1/P2 对话
  -> P1 变身为终局 Boss
  -> P2 击败 P1 获胜；P2 阵亡失败
```

P1 是前期助战者，自动锁定敌人射击，不能获得经验。P2 使用鼠标定向输出，并通过经验成长承担主要伤害。终局阶段中，P1 由键盘控制，P2 继续以鼠标射击完成对决。

## 操作说明

| 输入 | 作用 |
| --- | --- |
| `W` `A` `S` `D` | P1 移动 |
| 方向键 | P2 移动 |
| 鼠标移动 | P2 瞄准 |
| 鼠标左键 | P2 射击 |
| `Space` / `Enter` | 推进 Boss 后的剧情对话 |
| `F` | P1 终局 Boss：扇形弹幕 |
| `G` | P1 终局 Boss：冲锋 |
| `H` | P1 终局 Boss：召唤小兵 |
| `P` | 暂停或继续 |
| `R` | 重开当前游戏 |
| `1` | 演示快捷键：从生存阶段重置开始 |
| `2` | 演示快捷键：直接进入协作 Boss 战 |
| `3` | 演示快捷键：直接进入背刺剧情与终局阶段 |

`1`、`2`、`3` 仅用于开发、演示和快速回归，不是正式关卡选择界面。

## 快速开始

### 前置条件

- CMake 3.20 或更高版本。
- 支持 C++20 的编译器。
- Qt 6 的 Core、Widgets、Test 组件。
- 推荐使用 Ninja Multi-Config。

已在 Windows 上验证的组合为 Qt 6.8.3、Qt 官方 MinGW 13.1 与 Ninja Multi-Config。更完整的环境说明见 [docs/environment.md](docs/environment.md)。

### Windows

以下示例假设 Qt 安装在 `C:\Qt`。其他安装位置只需修改这两个环境变量，不要把本机路径写入 CMake 文件。

```powershell
$env:QT_ROOT = 'C:\Qt\6.8.3\mingw_64'
$env:MINGW_ROOT = 'C:\Qt\Tools\mingw1310_64'

cmake -S . -B build-qt6-mingw1310 -G "Ninja Multi-Config" `
  "-DCMAKE_PREFIX_PATH=$env:QT_ROOT" `
  "-DCMAKE_CXX_COMPILER=$env:MINGW_ROOT\bin\g++.exe"

cmake --build build-qt6-mingw1310 --config Debug
```

运行游戏前，让 Qt 与匹配的 MinGW 运行库优先于 MSYS、Anaconda 等环境中的 DLL：

```powershell
$env:Path="$env:QT_ROOT\bin;$env:MINGW_ROOT\bin;$env:Path"
.\build-qt6-mingw1310\code\Debug\survival_view_demo.exe
```

构建 Release：

```powershell
cmake --build build-qt6-mingw1310 --config Release
.\build-qt6-mingw1310\code\Release\survival_view_demo.exe
```

### Linux / WSL

先加载仓库提供的环境变量，再使用相同的 CMake 入口。Qt 6 的安装与图形会话配置因发行版而异，具体记录见 [docs/environment.md](docs/environment.md)。

```sh
. scripts/vcpkg-vars.sh
cmake -S . -B build -G "Ninja Multi-Config"
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

## 测试与验证

项目注册了四项 CTest：模型规则、ViewModel 通知、键盘鼠标输入回放和 GUI 冒烟测试。

```powershell
$env:Path="$env:QT_ROOT\bin;$env:MINGW_ROOT\bin;$env:Path"
ctest --test-dir build-qt6-mingw1310 -C Debug --output-on-failure
ctest --test-dir build-qt6-mingw1310 -C Release --output-on-failure
```

可单独执行 GUI 冒烟测试：

```powershell
.\build-qt6-mingw1310\code\Debug\survival_view_demo.exe --smoke
```

输入回放测试默认由 CTest 以无窗口模式执行；需要观察按键、鼠标和阶段切换时，可直接运行：

```powershell
.\build-qt6-mingw1310\code\Debug\survival_input_playthrough_tests.exe --visual -v1
```

最近一次 Windows Debug 与 Release 验证均为 `4/4` CTest 通过。详细命令和历史记录见 [docs/dev-log.md](docs/dev-log.md)。

## 工程结构

```text
code/
  app/          程序启动、对象装配、游戏循环
  common/       跨层值类型、快照与命令数据
  model/        游戏规则、碰撞、生成、阶段与胜负结算
  viewmodel/    只读场景/HUD 状态、命令转发与 Qt 通知
  view/         Qt 窗口、输入映射、QPainter 绘制
  assets/       Qt 资源、素材清单与许可文本
  tests/        模型、ViewModel 与输入回放测试
docs/           需求、环境、架构、素材和开发记录
scripts/        环境与素材校验辅助脚本
```

## MVVM 设计

- `GameModel`：维护玩家、敌人、子弹、障碍物、升级、Boss、剧情阶段和胜负规则；不依赖 Qt 窗口或 View。
- `GameSessionViewModel`：向界面暴露稳定的场景快照与 HUD 状态，并将输入、阶段切换和 Boss 技能命令转交给 Model。
- `GameSceneViewModel` 与 `GameHudViewModel`：分别服务场景绘制与 HUD 文本，通过具名 Qt signal/slot 通知刷新。
- `MainWindow` 与 `GameWidget`：收集键盘和鼠标输入、绘制快照，不直接修改游戏规则。
- `GameApp`：创建对象并完成 View、ViewModel、Model 之间的属性、命令和通知绑定。

详细约束、依赖方向与验收标准见 [docs/mvvm-architecture.md](docs/mvvm-architecture.md)。

## 素材与许可

运行时素材统一通过 Qt 资源系统加载。每个选用素材的来源、作者、许可与接入状态记录在 [code/assets/assets.json](code/assets/assets.json) 和 [docs/art-assets-status.md](docs/art-assets-status.md)，相关许可文本位于 `code/assets/source/licenses/`。

仓库没有单独声明统一的软件发布许可证。使用、分发或替换素材前，应分别核对其中的第三方许可要求；尤其是标记为需署名或需回查页面条款的素材。

## 已知边界

- 游戏仅支持本地同屏双人，不提供网络联机。
- 目前只有一个竞技场和固定的核心成长路线。
- 部分 Boss、UI 与特效素材仍是临时复用或待替换资源，详见素材状态文档。
- 演示快捷键保留在正式程序中，便于课程展示与回归测试。

## 协作与文档

日常集成使用 `dev`，稳定演示使用 `main`。功能开发应从最新 `dev` 创建个人分支，并以 PR 合并回 `dev`；提交不应携带构建目录、IDE 缓存或本机安装路径。完整规则见 [team_rule.md](team_rule.md) 与 [AGENTS.md](AGENTS.md)。

需求范围见 [docs/requirements.md](docs/requirements.md)，环境设置见 [docs/environment.md](docs/environment.md)，实现与验证记录见 [docs/dev-log.md](docs/dev-log.md)。
