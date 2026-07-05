# C++ 项目管理及工程实践

本仓库用于课程项目协作。当前第一项任务是先确定开发环境，但环境选择最好和项目主题一起考虑：命令行程序、GUI 程序、网络程序对工具链和库的需求不一样，过早安装很重的 GUI/网络组件可能会增加维护成本。

## 当前环境准备

根据课件 `Slides/SJ-26-1.pdf` 和 `Slides/SJ-26-2.pdf`，基础环境建议如下：

- 操作系统：Windows 和 Linux 两个平台都要考虑，当前 Linux 侧使用 WSL Ubuntu。
- 构建工具：CMake。
- 编译器：Linux 侧 `g++`，Windows 侧可选 Visual Studio 或 MinGW-w64。
- 构建生成器：推荐 `Ninja Multi-Config`，方便统一 Debug/Release 构建。
- 包管理：优先使用 `vcpkg`，后续通过 `vcpkg.json` 固定项目依赖。
- 版本控制：使用 Git，远程平台可在 GitHub、Gitee、GitLab 中选择。

uroncha 的 Linux/WSL 环境已经配置了基础工具，详情见 [docs/environment.md](docs/environment.md)。进入开发环境时执行：

```sh
. scripts/vcpkg-vars.sh
```

注意：`vcpkg`、构建目录、IDE 缓存、下载的二进制工具不提交到 Git。仓库里只提交脚本、说明、CMake 配置、源码和项目依赖声明。

## Windows/Linux 覆盖策略

不需要一开始每个组员都完整配置 Windows 和 Linux 两套环境。比较实际的安排是：

- 第一阶段：每个人先有一套稳定可开发的环境即可。例如当前可以先用 WSL Ubuntu 做 CMake/vcpkg/C++ 主逻辑开发。
- 第二阶段：确定项目主题和程序类型后，再按需要补齐 GUI、网络库、数据库、Docker 等专项环境。
- 第三阶段：交付前至少在 Windows 和 Linux 两个平台各构建、运行一次，确认跨平台没有问题。

按项目类型的建议：

- 命令行程序：可以主力在 Linux/WSL 开发，后期安排一位组员在 Windows 上用 Visual Studio 或 MinGW 验证。
- GUI 程序：建议尽早统一 Windows 和 Linux 的 Qt/FLTK 版本，因为界面库的版本差异更容易导致构建问题。
- 网络程序：可以先在 Linux/WSL 开发核心逻辑，后续在 Windows 验证；如果使用数据库或 Docker，要提前统一部署方式。

最省力的分工是：小组内有人负责 Linux/WSL 环境，有人负责 Windows 环境，项目通过 CMake 和 vcpkg 保持两边的构建方式一致。

## 按项目类型选择环境

### 命令行程序

偏向环境：

- CMake + Ninja Multi-Config
- `g++` / Visual Studio MSVC
- vcpkg 管理第三方库
- 可选 `fmt`、`spdlog`、`catch2` 或 `gtest`

适合算法、文件处理、数据处理、规则引擎、模拟器等项目。优点是环境轻，跨平台成本最低，适合先把项目主逻辑做扎实。

### GUI 程序

偏向环境：

- Qt + Qt Creator，或 CMake + Visual Studio / VS Code
- vcpkg 或 Qt 官方安装器管理 Qt
- 简单界面也可以考虑 FLTK

Qt 是主流选择，适合窗口、表格、图形视图、模型视图结构比较多的项目；FLTK 更轻，适合界面较简单的工具。GUI 项目需要尽早统一库和版本，否则组员之间容易出现构建差异。

### 网络程序

偏向环境：

- CMake + Ninja Multi-Config
- vcpkg 管理网络库
- 可选 `asio` / `boost-asio`、`httplib`、`curl`、`openssl`
- 如涉及服务端和数据库，可再考虑 Docker、MySQL/PostgreSQL/SQLite

网络项目需要先确定通信模式：客户端/服务器、HTTP API、即时通信、文件传输，还是局域网服务。数据库、协议和部署方式会明显影响环境配置。

## 需要小组一起决定

- 项目主题和程序类型：命令行、GUI、网络，或组合形式。
- Windows 侧工具链：Visual Studio 还是 MinGW-w64。
- GUI 库：Qt 还是 FLTK，或者不做 GUI。
- Git 平台和协作流程：GitHub、Gitee、GitLab，以及分支/PR 规则。
- 是否需要数据库、Docker、AI 辅助工具或学校正版软件。
- 是否统一代码目录结构，例如课件建议的 `code/` 目录。

## 可能涉及授权的软件

- Visual Studio Professional/Enterprise：可先查学校是否提供授权；Community 版本在很多学生/开源场景可用。
- Qt 商业版：开源版有 LGPL/GPL 约束，商业版付费；如果项目要闭源或分发，需要提前确认。
- JetBrains CLion：通常有学生授权。
- GitHub Copilot、Cursor、Claude/Codex 等 AI 工具：可能付费或有学校账号。
- Windows 11 / Windows Server 2022：如果需要完整 Windows 测试环境，可以查看学校授权。

## 下一步

建议先定项目主题。定题后再补充：

- `CMakeLists.txt`
- `vcpkg.json`
- 项目目录结构
- Debug/Release 构建命令
- 各组员 Windows/Linux 环境配置说明
