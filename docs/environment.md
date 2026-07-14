# C++ Project Environment

Notes from `Slides/SJ-26-1.pdf` and `Slides/SJ-26-2.pdf`.

The project topic is now a cross-platform GUI single-arena survival shooter using an MVVM-style architecture, with an expected full demo goal of local two-player co-op, `P2` mouse-aimed shooting, and a boss-after betrayal finale where `P1` transforms into the final boss. The current recommended stack is CMake + Ninja Multi-Config + vcpkg + Qt 6 Widgets.

## What Is Committed

- `scripts/vcpkg-vars.sh`: a small helper that loads each developer's local vcpkg/tool paths.
- `.gitignore`: ignores build output and `vcpkg_installed/`.

Do not commit the vcpkg repository, downloaded packages, build directories, IDE caches, or installed binary tools. Those are machine-local and can be large.

## Local Setup

Each developer can keep tools wherever they prefer. The default expected layout is:

```text
$HOME/tools/
  vcpkg/
  local/usr/bin/
```

For user `uroncha`, that is `/home/uroncha/tools`.

The script can also use custom paths:

```sh
export TOOLS_ROOT=/path/to/tools
# or:
export VCPKG_ROOT=/path/to/vcpkg
. scripts/vcpkg-vars.sh
```

Load the environment before building:

```sh
. scripts/vcpkg-vars.sh
```

This sets `CMAKE_TOOLCHAIN_FILE` when vcpkg is found.

After loading, CMake can use vcpkg through:

```sh
cmake -S . -B ../CppFactoryDesign-build -G "Ninja Multi-Config"
cmake --build ../CppFactoryDesign-build --config Debug
cmake --build ../CppFactoryDesign-build --config Release
```

The repository now contains real source code under `code/`, and the same CMake entry point is used for both tests and the Qt demo executable.

## GUI Stack For This Project

The project should align on one GUI stack early because GUI dependency versions are more likely to cause cross-platform build differences than plain command-line code.

Recommended baseline:

- Qt 6 Widgets for the main window, input handling, timers, painting, and optional resource files.
- C++20 for project code.
- CMake as the only required build entry point.
- vcpkg manifest mode for third-party libraries when practical.

Qt install options:

- Preferred first attempt: install Qt through vcpkg and declare the dependency in `vcpkg.json`.
- Fallback: use Qt's official installer, then document each developer's `CMAKE_PREFIX_PATH` or Qt kit setup locally. Do not commit machine-specific Qt paths.
- Emergency fallback: if Qt setup blocks the schedule, evaluate FLTK because the course examples already use it, but record the tradeoff in README and PR notes.

Minimum verification after the GUI skeleton exists:

```sh
. scripts/vcpkg-vars.sh
cmake -S . -B ../CppFactoryDesign-build -G "Ninja Multi-Config"
cmake --build ../CppFactoryDesign-build --config Debug
cmake --build ../CppFactoryDesign-build --config Release
```

Before final delivery, at least one Windows environment and one Linux/WSL environment should build or run the project, and the result should be recorded in `docs/dev-log.md`.

## Build And Run Targets

Current top-level targets of interest:

- `survival_view_demo`: the Qt GUI demo/game executable.
- `survival_model_tests`: model-layer regression tests.
- `survival_viewmodel_tests`: Qt/ViewModel regression tests.

Basic verification commands:

```sh
cmake --build <build-dir> --config Debug
ctest --test-dir <build-dir> -C Debug --output-on-failure
```

For GUI smoke verification:

```sh
<build-dir>/code/Debug/survival_view_demo --smoke
```

## Verified Windows Qt 6 Flow

As of 2026-07-11, the following Windows configuration was verified end-to-end on this repository:

- Qt: `6.8.3`
- Compiler: `MinGW 13.1.0` from Qt's official tool bundle
- Generator: `Ninja Multi-Config`
- CMake: `4.3.2`

### 1. Install Qt 6 And Matching MinGW

Install the command-line Qt installer:

```powershell
winget install --id miurahr.aqtinstall -e
```

Install Qt 6 Widgets and the matching MinGW toolchain:

```powershell
aqt install-qt windows desktop 6.8.3 win64_mingw --outputdir C:\Qt
aqt install-tool windows desktop tools_mingw1310 qt.tools.win64_mingw1310 --outputdir C:\Qt
```

This produces the verified layout:

- `C:\Qt\6.8.3\mingw_64`
- `C:\Qt\Tools\mingw1310_64`

If a developer installs to a different path, only the CMake and `PATH` values below need to be adjusted.

### 2. Configure

Run from the repository root:

```powershell
cmake -S . -B build-qt6-mingw1310 -G "Ninja Multi-Config" `
  -DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\mingw_64 `
  -DCMAKE_IGNORE_PREFIX_PATH=D:\anaconda3\Library `
  -DCMAKE_CXX_COMPILER=C:\Qt\Tools\mingw1310_64\bin\g++.exe
```

Notes:

- `CMAKE_PREFIX_PATH` points CMake at the Qt 6 package config files.
- `CMAKE_CXX_COMPILER` keeps the compiler aligned with the Qt package ABI.
- `CMAKE_IGNORE_PREFIX_PATH` is useful on machines that already have another Qt installation, especially Anaconda's Qt 5.

### 3. Build

```powershell
cmake --build build-qt6-mingw1310 --config Debug
cmake --build build-qt6-mingw1310 --config Release
```

### 4. Run

For an interactive run in the current terminal session:

```powershell
$env:Path='C:\Qt\6.8.3\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;' + $env:Path
.\build-qt6-mingw1310\code\Debug\survival_view_demo.exe
```

### 5. Verify

```powershell
$env:Path='C:\Qt\6.8.3\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;' + $env:Path
ctest --test-dir build-qt6-mingw1310 -C Debug --output-on-failure
.\build-qt6-mingw1310\code\Debug\survival_view_demo.exe --smoke
```

Verified result on 2026-07-11:

- `survival_model_tests`: passed
- `survival_viewmodel_tests`: passed
- `survival_view_demo --smoke`: passed

## Linux / WSL Status

Linux / WSL remains the recommended environment for general C++ development and shared CMake work. The existing environment helper is still:

```sh
. scripts/vcpkg-vars.sh
```

Typical configure/build flow:

```sh
cmake -S . -B build -G "Ninja Multi-Config"
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

Current status as of 2026-07-14:

- Base Linux/WSL C++ tooling is configured for user `uroncha`.
- The repository's Windows + Qt 6 path has been verified with actual build/test/run commands.
- WSL Ubuntu 24.04 has system Qt 6.4.2 installed under `/usr`; its CMake package entry is `/usr/lib/x86_64-linux-gnu/cmake/Qt6`.
- WSL Debug and Release builds both succeed, Debug and Release each pass `3/3` CTest targets, and the Debug GUI smoke target has been launched through WSLg.
- WSLg currently prints Mesa EGL/Zink device-probing warnings during GUI startup, but the Qt window renders and the smoke process exits successfully.

## Windows And Linux Coverage

Not every developer needs to fully configure both Windows and Linux at the beginning. The team should still make sure both platforms are covered before delivery:

- Early stage: each developer can start with one stable development environment.
- After choosing the project topic: install only the extra tools needed by that topic, such as Qt, networking libraries, databases, or Docker.
- Before delivery: build and run the project on both Windows and Linux.

Suggested split:

- Command-line project: develop mainly on Linux/WSL, then verify on Windows with Visual Studio or MinGW.
- GUI project: align Qt/FLTK versions on Windows and Linux early.
- Network project: develop core logic on Linux/WSL first, then verify Windows behavior and standardize database/deployment choices if needed.

## Configured For User `uroncha`

- Ubuntu 24.04 WSL has `g++`, `make`, `cmake`, `git`, and `gdb`.
- User-local tools are under `/home/uroncha/tools/local/usr/bin`:
  - `ninja` 1.11.1
  - `zip`
  - `unzip`
  - `pkg-config` via `pkgconf` 1.8.1
- `vcpkg` is cloned and bootstrapped at `/home/uroncha/tools/vcpkg`.

## Team Decisions

- Program type: GUI game.
- GUI library:
  - Qt 6 Widgets is the current recommendation.
  - FLTK remains the lightweight fallback if Qt setup becomes too costly.
- Package manager:
  - `vcpkg` is the course default and is already configured locally.
  - Conan is mainly worth considering if the team standardizes on Qt Creator workflows.
- Build generator:
  - Recommended cross-platform option: `Ninja Multi-Config`.
  - Windows alternatives: Visual Studio generator or MinGW Makefiles.
  - Linux alternative: Unix Makefiles.
- Git hosting/workflow: GitHub, Gitee, GitLab, or a self-hosted option such as Gogs.
- Repository layout: the slides suggest placing real code under a `code/` directory when there are multiple targets.

## Paid Or School-Licensed Software To Check

- Visual Studio: Community is free for many student/open-source uses, but check the school's policy if using Professional/Enterprise features.
- Qt: open-source LGPL/GPL editions can be free if the project satisfies license terms; commercial Qt is paid. Ask the team/school before choosing commercial Qt.
- JetBrains CLion: paid commercial IDE, usually available through free student licenses.
- GitHub Copilot, Cursor, Claude/Codex/other AI IDE tools: often paid or usage-limited; check whether the school provides accounts.
- Windows 11 / Windows Server 2022: may be available through school licensing if you need a Windows VM or dual-platform testing.

## Optional Later Installs

- `clang` / `clang-tidy` / `clang-format` for extra compiler checks and formatting.
- Qt Creator or Visual Studio on Windows, depending on the team workflow.
- Image/audio tools for preparing assets, as long as source files and licenses are tracked.
- Docker only if the team wants reproducible services or network/database dependencies.
