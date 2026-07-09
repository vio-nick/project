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

The actual source tree is still empty, so these build commands are a template for later.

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
