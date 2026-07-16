# 项目环境要求

本文是 `final` 分支的统一开发、构建和验收环境说明。项目采用 C++20、Qt 6 Widgets、CMake 和 Ninja Multi-Config，支持 Windows 与 Linux/WSL。

## 1. 必需工具

| 工具 | 最低或推荐要求 | 用途 |
| --- | --- | --- |
| Git | 2.x | 获取代码与分支协作 |
| CMake | 3.20 或更高 | 项目配置、构建和测试入口 |
| C++ 编译器 | 支持 C++20 | 编译 Model、ViewModel、View 和测试 |
| Qt | Qt 6，包含 Core、Widgets、Test | GUI、事件循环、资源系统和 Qt 测试 |
| Ninja | 支持 `Ninja Multi-Config` | 同一构建目录生成 Debug 和 Release |
| vcpkg | 推荐，非强制 | 管理后续第三方依赖和加载本地工具链 |

顶层 `CMakeLists.txt` 当前仍能查找 Qt 5，但最终开发和验收环境统一使用 Qt 6；Qt 5 不作为最终交付验证基线。

仓库目前没有 `vcpkg.json`，Qt 可以来自官方安装器或系统软件包。不要声称依赖已由 vcpkg manifest 锁定，也不要把个人机器上的 Qt、vcpkg 或编译器绝对路径写入 CMake 文件。

## 2. 已验证组合

| 平台 | Qt | 编译器 | CMake / Ninja | 状态 |
| --- | --- | --- | --- | --- |
| Windows 10/11 | Qt 6.8.3 | Qt MinGW 13.1 | Ninja Multi-Config | Debug、Release、CTest 和 GUI 已验证 |
| Ubuntu 24.04 / WSL2 | Qt 6.4.2 | GCC 13.3 | CMake 3.28、Ninja 1.11 | Debug、Release、CTest 和 GUI 烟测已验证 |

其他版本可以使用，但 Qt 库必须与编译器 ABI 匹配。例如，Qt MinGW 构建必须配套 MinGW 编译器，不能与 MSVC 或其他 MinGW 版本混用。

## 3. Qt 组件

项目配置时必须能找到以下 Qt 6 组件：

- `Qt6::Core`
- `Qt6::Widgets`
- `Qt6::Test`

Qt 资源编译、MOC 和 UIC 由 CMake 自动启用，不需要手工生成对应文件。

## 4. Windows 环境

推荐安装 Qt 6.8.3 和 Qt 官方配套的 MinGW 13.1，也可以使用与 Qt 安装包匹配的 MSVC 工具链。以下 PowerShell 示例使用环境变量保存本机安装位置，不修改仓库文件：

```powershell
$env:QT_ROOT = 'C:\Qt\6.8.3\mingw_64'
$env:MINGW_ROOT = 'C:\Qt\Tools\mingw1310_64'

cmake -S . -B build-qt6 -G "Ninja Multi-Config" `
  "-DCMAKE_PREFIX_PATH=$env:QT_ROOT" `
  "-DCMAKE_CXX_COMPILER=$env:MINGW_ROOT\bin\g++.exe"
```

构建 Debug 和 Release：

```powershell
cmake --build build-qt6 --config Debug
cmake --build build-qt6 --config Release
```

运行前应让 Qt 和配套编译器的 DLL 优先于 MSYS、Anaconda 或其他 Qt 环境：

```powershell
$env:Path="$env:QT_ROOT\bin;$env:MINGW_ROOT\bin;$env:Path"
.\build-qt6\code\Debug\survival_view_demo.exe
```

如果使用 MSVC，应选择与已安装 Qt 套件一致的 Visual Studio 生成器或编译器，并相应调整 `CMAKE_PREFIX_PATH`。

## 5. Linux / WSL 环境

Ubuntu 24.04 / WSL2 的基础软件包示例：

```sh
sudo apt update
sudo apt install build-essential cmake ninja-build qt6-base-dev qt6-base-dev-tools
```

仓库提供了本地 vcpkg 和工具路径加载脚本。按团队约定，配置前先执行：

```sh
. scripts/vcpkg-vars.sh
```

脚本默认查找 `$HOME/tools/vcpkg` 和 `$HOME/tools/local/usr/bin`，也允许在当前 shell 中通过 `VCPKG_ROOT` 或 `TOOLS_ROOT` 覆盖。脚本只设置当前终端环境，不应把展开后的个人绝对路径提交到仓库。

配置与构建：

```sh
cmake -S . -B ../CppFactoryDesign-build -G "Ninja Multi-Config"
cmake --build ../CppFactoryDesign-build --config Debug
cmake --build ../CppFactoryDesign-build --config Release
```

Linux 桌面可直接运行 GUI。WSL 需要 WSLg 或可用的 X11/Wayland 图形会话；无图形会话时仍可执行由 CTest 配置为最小平台插件的自动测试。

## 6. 运行与测试

主要构建目标：

- `survival_view_demo`：游戏 GUI。
- `survival_model_tests`：Model 规则测试。
- `survival_viewmodel_tests`：ViewModel 和绑定测试。
- `survival_input_playthrough_tests`：键盘、鼠标和完整流程回放测试。

运行全部测试：

```sh
ctest --test-dir ../CppFactoryDesign-build -C Debug --output-on-failure
ctest --test-dir ../CppFactoryDesign-build -C Release --output-on-failure
```

Linux / WSL GUI 烟测：

```sh
../CppFactoryDesign-build/code/Debug/survival_view_demo --smoke
```

Windows GUI 烟测：

```powershell
.\build-qt6\code\Debug\survival_view_demo.exe --smoke
```

最终交付前必须满足：

- Debug 和 Release 均可配置、构建。
- 四项 CTest 在至少一个目标平台全部通过。
- GUI 可以启动、绘制非空场景并正常关闭。
- Windows 与 Linux/WSL 各保留至少一次构建或运行记录，结果写入 `docs/dev-log.md`。

## 7. 常见问题

### CMake 找不到 Qt 6

确认安装了 Qt Core、Widgets 和 Test 组件，并通过当前 shell 的 `CMAKE_PREFIX_PATH` 指向 Qt 安装前缀。不要在 `CMakeLists.txt` 中写死本机路径。

### Windows 程序提示缺少 DLL 或入口点不存在

通常是 Qt 与编译器运行库版本不匹配，或 MSYS、Anaconda 的 DLL 排在 Qt 官方目录之前。重新检查 `PATH` 顺序，并确保 Qt 套件和编译器来自同一工具链。

### 找不到 Ninja

确认 `ninja --version` 可以运行。Linux / WSL 可以安装 `ninja-build`；Windows 可以使用 Qt 工具包、CMake 安装附带的 Ninja，或单独安装 Ninja。

### WSL 无法打开窗口

确认当前环境提供 WSLg 或有效的 `DISPLAY` / Wayland 会话。只做自动回归时可以直接运行 CTest，输入回放测试已配置无窗口平台插件。

## 8. 不应提交的本地内容

- 构建目录和 CMake 生成文件。
- vcpkg 仓库、下载缓存和 `vcpkg_installed/`。
- Qt、MinGW、MSVC、Ninja 等本机安装目录。
- IDE 缓存、用户设置和机器专用路径。
- 本地临时素材目录 `tmp/`。
- 教师原始课件；课程内容只保留整理后的 `docs/SJ-26-notes.md`。
- 已筛选完成的完整原始素材包；只提交 `code/assets/` 中实际使用的文件、来源登记和必要许可文本。

项目环境发生变化时，应同步修改本文、`README.md` 和 `docs/dev-log.md`，保证命令与实际 CMake 配置一致。
