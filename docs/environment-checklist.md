# 环境配置讨论清单

本文用于发给组员讨论下一步环境配置。项目方向已经定为 **C++ GUI 单场景生存射击游戏**，主方案是 **时间生存 + 双人协作抗 Boss + 背刺反转终局**，架构要求是 **MVVM**，构建方式以 **CMake + vcpkg + Ninja Multi-Config** 为主，GUI 框架暂定 **Qt 6 Widgets**。

## 1. 必须统一的核心组件

### Git

- 用于版本管理和协作。
- 仓库地址：`https://github.com/vio-nick/project.git`
- 分支规则：`main` 稳定展示，`dev` 日常集成，个人功能从 `dev` 拉分支。

### C++ 编译器

- Windows：优先 Visual Studio 2022 / MSVC，也可以讨论 MinGW-w64。
- Linux/WSL：`g++`。
- 需要支持 C++20。

### CMake

- 作为统一构建入口，避免依赖某个 IDE 的个人配置。
- 后续所有人都应能用 CMake 配置和构建项目。

### Ninja / Ninja Multi-Config

- 推荐统一使用 `Ninja Multi-Config`，方便同时支持 Debug / Release。
- 示例命令：

```sh
cmake -S . -B ../CppFactoryDesign-build -G "Ninja Multi-Config"
cmake --build ../CppFactoryDesign-build --config Debug
cmake --build ../CppFactoryDesign-build --config Release
```

### vcpkg

- 用来管理第三方依赖。
- 后续通过 `vcpkg.json` 固定依赖，避免每个人手动安装不同版本。
- 构建前加载环境：

```sh
. scripts/vcpkg-vars.sh
```

### Qt 6

- 暂定使用 Qt 6 Widgets 做 GUI。
- 需要讨论安装方式：
  - 优先方案：通过 vcpkg 安装 Qt，便于依赖统一。
  - 备选方案：使用 Qt 官方安装器，但不能把个人机器上的 Qt 绝对路径写进项目。
- 如果 Qt 安装成本太高，再讨论是否降级为 FLTK。

## 2. 建议安装的开发工具

### Windows

- Git
- Visual Studio 2022 或 MinGW-w64
- CMake
- Ninja
- vcpkg
- Qt 6 / Qt Creator 可选
- VS Code / Visual Studio / Qt Creator 三选一即可

### Linux / WSL

- `g++`
- `make`
- `cmake`
- `ninja`
- `git`
- `gdb`
- `vcpkg`
- Qt 6 相关依赖

## 3. 后续可能需要的项目依赖

暂时不急着全部安装，但需要提前考虑：

- `qtbase`：Qt Widgets、窗口、绘制、事件循环。
- 测试框架：`doctest` / `catch2` / `gtest` 三选一，用于 Model 层测试。
- 日志库：`fmt` 或 `spdlog`，方便调试。
- 音频支持：先不急，后期如果做音效再确认 Qt Multimedia 或其他方案。
- 资源管理：优先 Qt 资源系统或相对路径，不能写死个人路径。
- 双人输入：优先本地同屏方案，`P1` 使用 `WASD`，`P2` 使用方向键和鼠标；暂不引入网络依赖。

## 4. 素材相关工具和要求

需要准备图像素材：

- 玩家
- 双人玩家区分素材或颜色
- 敌人
- 子弹
- 场景地面 / 边界 / 障碍
- 掉落物 / 升级项
- Boss 或最终阶段提示
- 背刺反转阶段提示、Boss 技能提示和胜负 UI
- UI 图标

素材要求：

- 可先用占位图，后期统一替换。
- 素材必须记录来源和授权，优先原创、CC0 或允许学习项目使用的资源。
- 不提交来源不明的大型素材包。

## 5. 跨平台验证安排

不要求一开始每个人都配好 Windows 和 Linux 两套环境，但小组内要覆盖：

- 至少一人负责 Windows 构建验证。
- 至少一人负责 Linux / WSL 构建验证。
- 最终验收前需要记录两个平台的构建/运行结果。

## 6. 近期需要讨论决定的事项

1. Windows 侧统一用 Visual Studio 还是 MinGW-w64？
2. Qt 6 是用 vcpkg 安装，还是 Qt 官方安装器？
3. 是否所有人都使用 `Ninja Multi-Config`？
4. 测试框架选 `doctest`、`catch2` 还是 `gtest`？
5. 美术风格是像素风、几何占位风，还是后续统一找素材？
6. 双人输入方案是否统一为 `P1 = WASD`、`P2 = 方向键 + 鼠标`？是否需要给 `P2` 预留纯键盘瞄准后备方案？
7. `P1` 在 Boss 后背刺化身终局 Boss 时，默认技能键位和技能组合如何分配？
8. 是否先建 `dev` 分支，并从现在开始按 feature 分支开发？

## 7. 建议优先完成的环境目标

第一步先让每个人至少完成：

```sh
git clone https://github.com/vio-nick/project.git
cd project
. scripts/vcpkg-vars.sh
cmake --version
ninja --version
```

第二步等加入 `CMakeLists.txt` 和 `vcpkg.json` 后，再统一验证：

```sh
cmake -S . -B ../CppFactoryDesign-build -G "Ninja Multi-Config"
cmake --build ../CppFactoryDesign-build --config Debug
```

当前最关键的是先统一 **Qt 安装方式、Windows 工具链、vcpkg 使用方式**。这几个定下来，后面搭工程骨架、单场景生存循环和本地双人输入会顺很多。
