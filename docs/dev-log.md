# 实现日志

## 2026-07-17

### final 报告正文与最终运行截图

#### 已完成

- 依据 `README.md`、最终提交要求、MVVM 架构规范、开发日志、团队分工、Git 历史和当前 `code/` 实现，完整填写 `docs/report/main.tex`，覆盖成果展示、智能体使用说明、学习回顾、三位成员个人总结、课程建议和构建运行附录。
- 从 Windows 实机运行截图中选取 Stage 1、Stage 2、背刺对话、终局三项 Boss 技能和 Victory 共七张核心画面；暂停截图不纳入核心成果展示。
- 七张原图统一从 `2384 x 1341` 按 `(x=76, y=28, width=2233, height=1255)` 裁剪，只保留竞技场外框、HUD 和游戏区域，移除标题栏、窗口边框与任务栏；裁剪后的 PNG 加入 `docs/report/figures/`。
- 中期游戏截图、旧 CTest 截图和原自动回放截图不再作为最终成果图使用；选用新的 Git 历史截图和 `4/4` CTest 终端截图，分别作为团队协作与自动化验证证据。Git 历史图片仅用于展示提交与分支演变，不代表项目使用了截图界面对应的客户端工具。
- 报告补充实际分支策略演变：早期 `dev` 在严格 MVVM 重构后停止使用，后续日常集成转到 `mvvm`；`mid-term`、`final` 仅用于冻结里程碑并撰写报告，避免排版和 PDF 变更干扰玩法迭代。
- 依据提交 `b03afff5b1d97334746792d4c9b936067f66e3fb` 单独说明全流程自动模拟操作测试，记录真实 `MainWindow`/`GameWidget` 键鼠注入、三个操作场景以及 `--visual`/`--headless` 双模式，并与 Model、ViewModel 和 GUI 烟测明确区分。
- 重写智能体使用说明：仅记录实际使用的 Codex 内置检索、读取、差异、补丁和 shell 工具，以及经本地命令行调用的 Git、CMake、Ninja、CTest、XeLaTeX 与项目/Python 脚本；明确项目未配置 MCP Server，不为未使用的能力单设章节。
- 将持续维护 `docs/dev-log.md` 明确为智能体的核心职责之一，要求记录已完成事项、验证命令、失败原因、已知限制和下一步，为成员交接、PR、后续智能体会话和最终报告提供可追溯事实；日志结论仍须人工复核。
- 明确贴图、美术、UI 和特效采用人工优先的审核方式：HUD、血条、对话气泡、召唤圆圈和冲刺特效等问题主要由成员通过实机试玩、截图对比和逐帧观察发现并定稿，Codex 负责按反馈实现、构建、回归和记录，不替代最终视觉判断。
- 依据 `docs/mvvm-architecture.md` 重写学习回顾中的“知识掌握”部分，分别说明 Model、ViewModel、View、App 与 `common/` 的实际功能、禁止越界事项，以及属性、命令、通知三类绑定在当前项目中的数据流。
- 结合开发日志与 Git 历史扩写三位成员个人总结中的挑战和反思：成员 A 补充真实 Model 接入、相反方向键状态、MVVM 通知机制迭代和 Qt 自动输入重载错误；成员 B 补充复杂玩法恢复、Boss 绕障抖动、实体重叠及刷怪密度校准；成员 C 补充 Windows DLL 冲突、素材许可与清单、临时素材误跟踪和文档收口。个人总结统一改为当事人第一人称叙述，不使用“历史显示”“由提交可知”等旁观式证据表达，也不在个人反思中罗列提交号。
- 单独重写成员 C 的挑战与成长反思：明确 Windows Release 在构建成功后仍因错误 MinGW DLL 以 `0xc0000139` 退出的排查和修复过程；将素材工作拆分为许可证、知识产权与再分发审核，以及冲刺方向、UI 缩放、血条槽框错位、Stage 3 重复血条等实际画面适配，说明这些问题需要定向修改 View 层并由成员实机审核；同时说明从已验证提交迁出 `mid-term`、`final` 静态报告分支，只修改报告材料，以隔离报告收口与活动功能迭代。
- 删除构建附录中的 A.5“补充说明”，将附录收敛为环境、编译、测试和运行四项复现指令；通读报告并重构否定式和对照式表述，优先直接说明项目采用的分支、测试、工具、MVVM 职责、素材流程和验证方式，仅在未配置 MCP、逐字记录范围、故障现象及未验证平台等必要边界保留否定表达。
- 智能体逐字对话未进入仓库；关键对话表仅按开发日志和提交历史整理为可追溯的任务级摘要。

#### 验证

- 七张最终运行截图均为 `2233 x 1255`，已逐张检查裁剪范围，并在 PDF 中检查 HUD、素材、Boss 血条、剧情气泡、三项终局技能和胜利覆盖层。
- Ninja Multi-Config 的 Debug、Release 构建均成功；两个配置的 CTest 均为 `4/4` 通过。
- 使用 WSL 本地 `/home/uroncha/.local/bin/xelatex -synctex=1` 在 `docs/report/` 连续构建，生成 23 页 A4 文档并保留 `main.synctex.gz`；最终日志无 warning、overfull 或 underfull，封面、目录、图片、长表格和命令附录均无裁切或重叠。
- 已从最终 PDF 复核“智能体配置与内置工具”“规则文档、脚本与日志记录”“团队成员与智能体的分工协作机制”三部分，确认未将 MCP 或未使用的客户端写成项目工具，并清楚区分人工视觉决策与智能体执行职责。
- 已逐页复核三位成员扩写后的个人总结，挑战与反思标题、正文和跨页段落均可正常阅读，未出现孤立标题、遮挡或内容溢出。
- 已复核目录和附录页面，附录仅保留 A.1 至 A.4；PDF 全文检索未再出现“不是……而是……”“而不是”等对照句，保留的否定表达均用于说明真实工具边界、记录范围、故障现象或未验证平台。

### final 报告固定信息与指令附录

#### 已完成

- 恢复项目名称、学院、三位成员姓名与学号，并同步恢复 PDF 作者和页眉署名；最终提交日期继续保留为待填写项。
- 在报告末尾新增“构建、测试与运行指令”附录，预留环境准备、配置与编译、测试、运行及补充说明五部分。

#### 验证

- 使用 XeLaTeX 构建成功，生成 9 页 A4 模板 PDF，最终编译日志无警告。
- 已检查封面、目录和 Appendix A 页面，固定信息、编号和占位内容均正确显示。

## 2026-07-16

### final 报告模板导入与重构

#### 已完成

- 从最新 `origin/mid-term` 提交 `51a6da7` 导入 `docs/report/` 的样式、参考文献和图片等模板基础，保留原路径与文件名。
- 将 `docs/final_submit_requirements.md` 纳入版本控制，并依据其中“项目成果与总结（PDF 文件）”要求重写 `docs/report/main.tex`。
- 新模板只保留封面、目录、章节、三个运行截图占位、关键人机对话表和填写注释，不沿用中期报告正文；同步重新生成 `main.pdf`。

#### 验证

- 使用 XeLaTeX 在仓库外构建成功，生成 7 页 A4 模板 PDF。
- 已检查封面、截图占位、智能体记录表和个人总结页面，未发现内容溢出或 LaTeX 警告。

### final 分支课件与原始素材清理

#### 已完成

- 从 `final` 删除教师原始课件目录 `Slides/` 的 283 个文件，仅保留整理后的 `docs/SJ-26-notes.md`。
- 删除 `SnoopethDuckDuck Guns/` 的 255 个原始素材包文件；游戏实际使用的两张枪械 PNG 已位于 `code/assets/images/weapons/`，对应 CC0 文本已位于 `code/assets/source/licenses/`。
- 将 MVVM 架构文档的依据链接从已删除的课件 PDF 改为保留的课程笔记。

#### 验证

- 已核对两张正式枪械 PNG 与原包选用文件的 SHA-256 完全一致，Qt 资源表只引用 `code/assets/` 下的正式文件。
- Debug 构建成功，CTest 为 `4/4` 通过，其中包含 GUI 烟测。

### final 分支文档收敛

#### 已完成

- 从当前 `main` 创建 `final` 分支，用于最终交付整理。
- 删除 `docs/art-assets-checklist.md`、`docs/art-assets-status.md`、`docs/environment-checklist.md` 和 `docs/environment.md`，减少重复且已经过期的说明入口。
- 将 `docs/requirements.md` 重写为统一环境要求，明确 CMake 3.20+、C++20、Qt 6 Core/Widgets/Test、Ninja Multi-Config、Windows 与 Linux/WSL 工具链，以及构建、运行、测试和常见故障处理方式。
- 同步更新 README、AGENTS 和团队分工文档中的引用；素材来源改以 `code/assets/assets.json` 和许可证目录为准。

#### 验证

- 按新环境要求加载 `scripts/vcpkg-vars.sh`，Debug 构建成功。
- Debug CTest 为 `4/4` 通过，其中包含 GUI 烟测。
- 已检查当前文档入口，不再包含指向四个已删除文档的链接。

### MVVM 更新集成与临时素材清理

#### 已完成

- 将 `mvvm` 分支截至 `a55fc62` 的 HUD、Boss 表现和冲刺特效更新合并到 `main`，并在冲突处理中完整保留两边的开发日志。
- 从 `main` 删除 `tmp/` 下 979 个已跟踪临时素材文件，清理约 66 MB 工作树内容；`.gitignore` 继续忽略本地 `tmp/`，运行时正式素材仍统一来自 `code/assets/`。
- 更新美术素材状态说明，将 `tmp/` 路径明确为不随仓库分发的历史本地筛选位置。

#### 验证

- WSL Ubuntu 24.04 + Qt 6.4.2：Ninja Multi-Config 的 Debug、Release 构建均成功。
- Debug、Release CTest 均为 `4/4` 通过，其中包含模型、ViewModel、输入全流程和 GUI 烟测。
- `cmake -P scripts/validate-assets.cmake` 仍报告 5 个既有错误：3 个已登记障碍物文件缺失，2 个武器文件未登记；本次 MVVM 合并未修改这些素材或清单文件。

#### 已知限制

- 素材清单的 5 个既有错误仍需单独修复，当前不能将素材校验记为通过。

### HUD、Boss 表现与冲刺特效修正

#### 已完成

- 将 P1、P2 生命槽从场地世界坐标移到左上角和右上角 HUD，P2 经验槽一并归入右侧属性框；普通阶段的操作提示分别放到对应角色属性框下方。
- 最终 PvP 阶段不再重复显示 P1 顶部生命槽，只保留底部 Boss 总血条；左上角改为 P1 Boss 技能面板，显示 `WASD` 和 `F/G/H` 的实时冷却。
- HUD 以 `960 x 540` 为设计基准，玩家属性框、生命/经验槽、操作提示和 Boss 总血条随实际视口等比缩放，并设置极端窗口尺寸下的缩放边界。
- 修正 `64 x 16` 生命/经验素材的边框、填充层级和轨道映射；Boss 总血条使用槽框内部精确轨道绘制，满血填满、扣血从右侧连续缩短，低至 `1/32` 时仍保留可见红条。
- 普通敌人和召唤物移除金色槽框，仅保留贴近实体头顶的简洁红色血条；移除召唤物长期显示的金色圆圈，保留短暂召唤出现特效。
- Boss 总血条保持原始 `4:1` 比例并移到场地底部中央；阶段提示移动到顶部中央，避免覆盖两侧玩家 HUD。
- 最终 Boss 继续使用 P1 玩家输入和既有 Boss 技能规则，不改为敌人 AI 模板；根据最后移动/瞄准方向左右翻转，静止时固定为静止帧，移动时才播放循环动画，并移除偏位的攻击方向辅助线。
- 将阶段 2 与阶段 3 的冲刺特效改为独立 View 事件：冲刺开始时记录 Boss 坐标和方向，之后特效留在原地，不再跟随实体；以图集每帧左下角作为锚点，并将素材天然的右上展开方向旋转到冲刺反方向。

#### 验证

- WSL Ubuntu 24.04 + Qt 6.4.2：Debug、Release 的 Ninja Multi-Config 构建均成功，CTest 均为 `4/4` 通过。
- 已运行 Debug 可视化全流程输入回放，结果为 `5 passed, 0 failed`；通过 WSLg 和 Windows 实机截图检查普通/全屏 HUD、最终 Boss 血条、八方向冲刺位置与朝向。

#### 已知限制

- 阶段 2 协作 Boss 当前具备冲刺、弹幕和投射物攻击，但尚未实现召唤技能。
- 冲刺特效锚点和旋转完全位于 View 层，未为此修改 Model；后续更换图集时需要按新素材的局部原点重新校准。

### README 完善

#### 已完成

- 将 `README.md` 从阶段规划说明调整为当前可玩版本的项目入口，补充实际游戏流程、完整操作表、Windows/WSL 构建、运行与测试命令。
- 补充四项 CTest 的覆盖范围、MVVM 职责、资源许可入口、已知边界和团队协作分支约定，并链接到需求、环境、架构、素材状态和开发日志文档。
- 明确 `1`/`2`/`3` 是演示快捷键，避免将其误解为正式关卡选择功能。

#### 验证

- 已核对 README 中的构建目标、输入键位、阶段流程、测试命令与当前 `CMakeLists.txt`、`MainWindow`、输入回放测试和开发日志一致。

### PvP 前背刺对话

#### 已完成

- 在协作 Boss 击败和 `3` 快捷进入 PvP 的共同切换路径中新增 `finalDialogue` 阶段；场景会定格在 Boss 战结束时，P1/P2 仍保留协作形态与当前位置，双方战斗、P1 技能和 PvP 结算保持冻结。
- `GameWidget` 改为在当前说话角色嘴边绘制单句对话气泡，依次呈现 P2 对胜利的确认、P1 对利用与竞技场规则的揭示，以及“最后一轮开始”的背刺宣言；不再使用全屏文字面板。
- 通过 `MainWindow -> GameSessionViewModel -> GameModel` 的 `Space` / `Enter` 命令逐句推进剧情；仅在第五句确认后才将 P1 变身为最终 Boss 并进入 `finalBattle`，继续使用既有 `F/G/H` 与 P2 鼠标射击操作。
- 模型、ViewModel 和真实键盘输入回放测试均覆盖“五句对白逐句推进、最终确认后进入 PvP”的流程。

#### 验证

- Windows + Qt 6.8.3 + MinGW 13.1：`cmake --build build-qt6-mingw1310 --config Debug` 和 `ctest --test-dir build-qt6-mingw1310 -C Debug --output-on-failure` 均成功，4/4 测试通过。
- Windows + Qt 6.8.3 + MinGW 13.1：`cmake --build build-qt6-mingw1310 --config Release` 成功；将 Qt 与 MinGW 运行库置于 `PATH` 前面后，Release CTest 同样 4/4 通过。初次运行受到 MSYS 运行库抢先加载影响，以 `0xc0000139` 退出，未进入测试逻辑。

### 已完成

- 新增 `survival_input_playthrough_tests`，通过 Qt Test 向真实 `MainWindow` 和 `GameWidget` 注入按键与鼠标事件。
- 覆盖 `W/A/S/D`、方向键、`1/2/3`、`P`、`R`、`F/G/H` 以及鼠标左键瞄准/射击。
- 使用固定的轻量测试配置模拟 PvP 收尾：P2 鼠标射击击败最终 Boss，并断言游戏进入 `victory`。

### 验证

- 已执行 `cmake --build build-qt6-mingw1310 --config Debug --target survival_input_playthrough_tests`，构建成功。
- 修复了测试辅助函数将 `Qt::Key` 退化为 `int` 的问题。该转换错误调用 Qt Test 的 ASCII 按键重载，方向键会在 `qasciikey.cpp` 触发断言并以 `0xc0000602` 退出。
- 已执行 `ctest --test-dir build-qt6-mingw1310 -C Debug -R survival_input_playthrough_tests --output-on-failure`，结果为 `1/1` 通过。
- PvP 胜利回放使用 `420` 的正常投射物速度，避免现有最终 Boss 碰撞仅检查投射物帧末位置时出现跨越目标的测试假阴性。
- 新增 `--visual` 回放参数：使用正常 Qt 窗口显示按键和鼠标输入，每一步保留短暂停顿，方便人工观察自动回放从移动、阶段切换、Boss 技能到胜利的过程。
- `survival_input_playthrough_tests.exe` 现在无参数即启动与实际程序一致尺寸的可视化回放，可直接双击运行；CTest 显式传入 `--headless`，继续执行快速无窗口回归测试。
- 已直接无参数运行 `survival_input_playthrough_tests.exe -v1`，可视化回放完成并以退出码 `0` 结束，验证双击执行路径可用。
- 为 P1/P2 接入 SnoopethDuckDuck Guns Pack 1 的 CC0 枪支素材：P1 使用 `1px/54.png`，P2 使用 `1px/59.png`。枪图在 View 层从原始右向朝向按 `aimDirection` 旋转，P1 自动瞄准和 P2 鼠标瞄准均会同步更新持枪方向。
- Debug 构建、输入回放测试（`1/1` 通过）、GUI 烟雾测试和可视化回放均已完成；可视化进程以退出码 `0` 结束。资源清单新增 `provided` 来源类型，用于记录带有 CC0 许可但未附公开下载 URL 的用户提供素材。
- 已执行 `survival_input_playthrough_tests.exe --visual -v1`，可视化回放完成且进程以退出码 `0` 结束。

本文用于记录项目每天的推进、验证方式、风险和后续任务。每次较大的代码或文档变更后，都应补充一条简短记录，方便写 PR 描述和最终报告。

> 语言约定：本日志的标题、说明、结论和后续记录一律使用中文；代码标识符、命令、路径和产品名称保留原文。新更新的日志插入到本文开头。

## 2026-07-16

### P0 经验球与障碍贴图

#### 已完成

- 将仓库内的五帧经验球候选提升为正式资源，并在场景中按游戏时间循环绘制。
- 使用 Anokolisa `Rocks.png` 图集替换障碍物的墙体纹理占位，按耐久阈值选择完整、受损和濒毁岩石单元；未使用不可重新分发的 Qoupy 候选。
- 四项资源已加入 Qt `.qrc` 和 `assets.json`，运行时不依赖 `tmp/`。

#### 验证

- Release 构建成功，Release CTest 为 `3/3` 通过。
- 已执行 `cmake -P scripts/validate-assets.cmake`，结果为 32 项 ready、35 项 planned、0 个错误。

### 左上游戏内状态栏

#### 已完成

- 将原先显示在窗口底部的长状态文本替换为 `GameWidget` 左上角的紧凑 HUD，面板固定为最多 `258 x 86` 像素，避免大面积覆盖竞技场。
- HUD 直接读取场景快照显示 P1/P2 血量、P2 等级/经验/伤害和操作提示；最终 PvP 时显示 P1 Boss 的 `F/G/H` 技能冷却。
- 隐藏 `QMainWindow` 底部状态栏，并将 Boss/Final 阶段横幅移动到右上，避免与左上 HUD 重叠。

#### 验证

- Release GUI 目标重新构建成功，完整 Release CTest 为 `3/3` 通过，并直接执行 `survival_view_demo --smoke` 验证正常退出。
- Debug 构建已完成 HUD 相关源码编译；最终链接被启动于本次修改前且无窗口标题的 `survival_view_demo.exe` 占用。为避免终止可能属于其他使用者的进程，本次未强制结束该进程。

### 演示阶段快捷选择

#### 已完成

- 新增 `GameStage` 命令：按键 `1` 重置并进入小怪生存阶段，`2` 重置后直接生成协作 Boss，`3` 重置后直接将 P1 转化为最终 Boss 并进入 PvP。
- 键盘事件仍由 `MainWindow` 收集，通过 `GameSessionViewModel` 转发到 `GameModel`；View 未直接修改规则状态。
- 每次阶段选择都会清理旧的敌人、子弹和经验球，恢复两名玩家可用状态；因此可从失败、胜利或任意战斗中直接重试 PvP。
- 状态栏补充 `1 Survival 2 Boss 3 PvP` 提示，保留原有 `P` 暂停、`R` 重开与 `F/G/H` 最终 Boss 技能键。

#### 验证

- 新增模型测试覆盖三个阶段的初始阶段、协作 Boss、P1 最终 Boss 形态和清场状态。
- 新增 ViewModel 测试覆盖阶段命令更新场景快照与 HUD。
- Windows Qt 6.8.3 + MinGW 13.1：Debug 与 Release 均构建成功，`ctest --test-dir build-qt6-mingw1310 -C <config> --output-on-failure` 在两个配置下均为 `3/3` 通过，包含 GUI `--smoke`。

### 已选子弹、特效与状态条接入

#### 已完成

- 将 17 项 `ready` 素材加入 `code/assets/assets.qrc`，使全部 28 项正式素材由 Qt 资源系统随可执行文件加载，不依赖工作目录。
- `GameWidget` 以图集单元绘制玩家和敌方子弹，并用对应预警图集替换两类 Boss 冲锋时的圆形占位提示。
- View 通过相邻快照检测受击、升级、变身、敌人生成/召唤和障碍物消失，为 7 类一次性特效建立短时事件队列；Model 和 ViewModel 的接口未改动。
- 普通生命条、Boss 生命条和经验条均改为使用 ElvGames 框体与按比例裁剪的填充贴图；Boss 条在协作 Boss 或 P1 最终 Boss 存在时显示在场地顶部。
- 更新 `docs/art-assets-status.md`：全部 28 项 `ready` 素材均已接入，已选未接入项归零。

#### 验证

- 已执行 `cmake -P scripts/validate-assets.cmake`，结果为 28 项 ready、39 项 planned、0 个错误。
- Windows Qt 6.8.3 + MinGW 13.1：Debug 与 Release 均成功构建 `survival_view_demo`、模型测试和 ViewModel 测试目标。
- Debug 与 Release 均执行 `ctest --test-dir build-qt6-mingw1310 -C <config> --output-on-failure`，每个配置均为 `3/3` 通过；其中包括 GUI `survival_view_demo --smoke`。
- Release 测试需将 `C:\Qt\6.8.3\mingw_64\bin` 和 `C:\Qt\Tools\mingw1310_64\bin` 置于 `PATH` 前端，避免 MSYS/Anaconda 的 MinGW DLL 造成 `0xc0000139` 运行时入口点错误。

#### 已知限制

- 图集颜色行和子弹单元范围目前按素材登记中的推荐行选择；后续美术定稿时应补充集中式 spritesheet 元数据，避免将行号和帧数继续分散在 View 绘制代码中。

## 2026-07-15

### 第二批子弹、特效与 HUD 素材筛选

#### 已完成

- 从 BDragon1727 的 16x16 Effect and Bullet 图集中选入绿色玩家弹幕 atlas 和火焰敌方弹幕 atlas，保留完整图集供后续实现选择具体单元格与动画范围。
- 从 750 Effect and FX 免费包中按语义筛选 7 张图集，分别用于障碍破碎、召唤、玩家/敌人受击、升级、P1 变身和敌人生成；未将约 57 MB 的完整素材包提交到正式目录。
- 追加选用 `Free/Part 9/448.png` 作为两类 Boss 的冲锋启动特效：图集为 10 帧 x 9 色行的 64x64 单元，建议协作 Boss 使用棕/灰扬尘行、最终 Boss 使用红/紫能量行，并在约第 4 帧最大爆发时开始实际前冲。
- 从 ElvGames Free Inventory 中选入普通生命条、Boss 生命条和经验条的框体与填充素材，并将要求署名的原始授权说明保存到 `code/assets/source/licenses/`。
- `assets.json` 为每张编号特效图记录了原始 Part/编号、单元格规格、来源页面和授权复核要求，方便后续实现者准确裁剪。
- 冲锋同步需要规则层提供短暂 wind-up 状态；仅播放 View 动画无法延迟当前实际位移，本轮只记录交接约束，不修改实现。
- 本轮只整理正式资源候选，没有把新素材加入 Qt `.qrc`，也没有修改 View、Model 或 ViewModel。

#### 验证

- 已执行 `cmake -P scripts/validate-assets.cmake`，结果为 28 项 ready、39 项 planned、0 个错误。
- 已执行 `git diff --check`；本次未修改 C++ 或构建目标，因此未重新编译游戏。

### 首批像素素材接入

#### 已完成

- 使用 Qt `.qrc` 将首批 9 个运行时素材嵌入 `survival_view_demo`，避免依赖启动目录或开发者本机绝对路径。
- P1/P2 使用 sscary 男女冒险者六方向 Idle/Walk 图集；View 比较连续场景快照中的位置判断走动状态，根据瞄准方向选择对应行，并按游戏时间推进动画帧。
- 普通追踪敌人、远程敌人、召唤物、协作 Boss 和 P1 最终 Boss 使用 Anokolisa Pixel Crawler 的兽人/骷髅动画图集；召唤物与冲锋状态继续保留轮廓提示。
- 敌人图集缺少完整方向帧，View 会根据连续位置变化进行水平镜像，使左右追踪方向与移动一致；上下移动继续沿用素材原始朝向。
- 场地使用 Anokolisa 地面 tile 平铺，边界和可破坏障碍使用墙体 tile 纹理；障碍低耐久时叠加原有损坏色彩反馈。
- 移除玩家周围外显的圆形判定圈，将角色显示尺寸略微放大，并让人物躯干/武器视觉中心、瞄准线起点与 Model 的玩家逻辑中心对齐；本次未改变碰撞或子弹生成规则。
- 所有贴图加载和帧裁剪均保留几何图形回退，资源异常时仍能显示可玩场景。
- `assets.json` 已将 11 项改为 ready 并记录来源与许可证；Anokolisa 条款原文保存于 `code/assets/source/licenses/`，sscary 条款标记为发布前必须复核。

#### 验证

- 已执行 `cmake -P scripts/validate-assets.cmake`，结果为 11 项 ready、56 项 planned、0 个错误。
- WSL Qt 6.4.2 + GCC 13.3.0：Debug 构建成功，Qt AUTORCC 正常生成并链接资源代码。
- 已执行 Debug CTest，模型、ViewModel 和 GUI smoke 共 `3/3` 测试通过。
- Release 构建成功，Release CTest 同样为 `3/3` 测试通过。
- 已通过 WSLg xcb 软件渲染运行 `survival_view_demo --smoke`，进程正常退出。

### 美术素材准备清单

#### 已完成

- 根据当前 `code/` 中已经实现的玩家形态、敌人类型、投射物、经验、障碍、Boss 技能、升级和阶段界面，新增 `docs/art-assets-checklist.md`。
- 清单按核心画面、战斗特效、HUD、键位和可选动画分级，并为每项素材固定建议文件名、保存路径、规格、来源链接和许可证填写位置。
- 明确当前 `960 x 540` 场地及碰撞尺寸基准，避免素材制作后因锚点、比例或资源路径不一致而返工。
- 创建 `code/assets/` 运行时素材和源文件目录，以 `.gitkeep` 保留空目录，并新增包含 65 个预期文件的 `assets.json` 来源与许可证清单。
- 新增 `scripts/validate-assets.cmake`，检查清单结构、路径、状态、URL、文件存在性、ready 素材必填信息以及未登记文件。
- 在项目根目录约定忽略的 `tmp/` 作为本地素材下载和评估工作区，避免压缩包、预览图及未筛选资源被误提交。

#### 验证

- 已人工核对清单与 `GameConfig`、`GameSnapshot`、`GameWidget` 和升级/Boss 技能枚举的一致性。
- 已执行 `cmake -P scripts/validate-assets.cmake`，初始结果为 65 项 planned、0 项 ready、0 个错误。
- 本次未修改 C++ 源码或构建目标，因此未重新编译游戏。

### 可破坏墙体与子弹撞墙落地

#### 已完成

- 将障碍物从静态场景元素扩展为带生命值的可破坏实体：`GameModel` 统一维护墙体生命、销毁判定与快照同步，`View` 仍只读取快照并绘制，不参与规则结算。
- 所有子弹现在都会进行路径级的撞墙检测，命中墙体后立即销毁并按伤害值扣除墙体生命，不能再穿墙命中墙后的玩家、敌人或终局 Boss。
- 协作 Boss 冲锋与终局 `P1 Boss` 冲撞在撞到墙体时会同时被拦停并对墙造成额外破坏；墙体生命归零后会从场景快照中移除，后续实体即可穿过该缺口。
- `GameWidget` 新增墙体耐久可视反馈：墙体会随血量下降改变颜色，并在顶部显示小型耐久条，保持表现层只读快照。
- 新增模型测试覆盖“子弹撞墙即销毁”“子弹可击碎墙体”以及“终局 Boss 冲撞会伤害墙体”。

#### 验证

- 已执行 `cmake --build build-dev-current --config Debug`。
- 已执行 `ctest --test-dir build-dev-current -C Debug --output-on-failure`。
- 本次修改完成后会直接启动 Debug 游戏进行实机确认。

### 障碍物阻挡移动落地

#### 已完成

- 在 `common` 快照中新增障碍物矩形数据，并在 `GameModel` 中补齐默认四角掩体初始化、圆形实体对矩形障碍的阻挡与滑动规则。
- 玩家、敌人和终局 `P1 Boss` 现在都会经过统一的“边界 + 障碍物”移动修正；横向或纵向高速位移穿过墙体时，也会按路径穿越检测被拦停。
- `GameWidget` 新增掩体绘制，使场景中的阻挡不再表现为空气墙。
- 为避免小尺寸纯模型测试 arena 被默认掩体干扰，障碍物仅在足够大的场地中自动生成；实际游戏默认场地仍保留四角掩体。
- 新增模型测试覆盖“玩家被墙阻挡”和“终局 Boss 冲撞被墙阻挡”两类核心场景。

#### 验证

- 已执行 `cmake --build build-dev-current --config Debug`。
- `ctest --test-dir build-dev-current -C Debug --output-on-failure` 结果为 `3/3 tests passed`。
- `survival_view_demo` 的 Debug smoke test 已随 `ctest` 通过，且本次修改后会直接启动 Debug 游戏进行实机确认。

### 实体防重叠修正

#### 已完成

- 在 `GameModel` 的每帧碰撞结算末尾新增圆形实体分离逻辑，对存活中的玩家、终局 Boss 和敌人执行位置修正，避免多个实体长时间互相重叠。
- 保留原有伤害、目标选择、阶段切换和拾取规则不变；本次仅将“实体不能挤在同一位置”的规则放回 Model，View 继续只负责读取快照并绘制。
- 新增模型测试覆盖“玩家与玩家重叠后会被顶开”以及“玩家与敌人重叠后会被顶开”两类基础场景。

#### 验证

- 已执行 `cmake --build build-dev-current --config Debug`、`ctest --test-dir build-dev-current -C Debug --output-on-failure`，并在验证后直接启动 Debug 游戏进行实机确认。

### 阶段提示遮罩与横幅

#### 已完成

- 在 `GameWidget` 中补充了仅依赖只读快照的阶段提示层：协作 Boss 战与终局 PvP 会显示顶部横幅，暂停、失败和胜利会显示居中半透明遮罩与操作提示。
- 本次改动仅发生在 View 绘制层，未将规则判断下沉到界面；阶段来源仍完全由 `GameSnapshot::hud.phase` 驱动，保持现有 MVVM 责任边界不变。

#### 验证

- 已执行 `cmake --build build-dev-current --config Debug`、`ctest --test-dir build-dev-current -C Debug --output-on-failure`，并在验证后直接启动 Debug 游戏进行界面确认。

### 终局 P1 冲撞距离下调

#### 已完成

- 将终局 PvP 中 `P1` 冲撞技能的持续时间从 `0.45` 秒下调到 `0.27` 秒，在保留原有冲撞速度倍率的前提下，将总位移缩短为原来的 `0.6` 倍。

#### 验证

- 已执行 `cmake --build build-dev-current --config Debug`，并在构建完成后直接启动 Debug 游戏进行手感确认。

### P1 反转终局与本地 PvP 收尾

#### 已完成

- 在跨层快照与命令契约中补齐终局阶段、玩家形态与 `BossAbility`，使 `Model / ViewModel / View` 能以同一套只读状态驱动 `P1` 终局 Boss 表现、冲锋高亮和技能冷却显示。
- 协作 Boss 被击败后，`GameModel` 现在会清空协作阶段遗留的敌人、子弹与经验球，重置双方位置，并将 `P1` 切换为满血终局 Boss，`P2` 以满血状态保留已有等级、经验成长属性进入收尾战。
- 终局阶段中，`P1` 停用自动攻击并改为使用 `WASD` 移动、`F/G/H` 释放扇形弹幕、定向冲锋和召唤小兵；`P2` 保持原有方向键移动、鼠标瞄准和手动射击。
- 结算规则更新为：`P2` 被 `P1 Boss`、小兵或敌方投射物击败时立即失败，`P2` 击败 `P1 Boss` 时立即胜利；召唤小兵不会掉落经验球。
- 新增并修正模型与 ViewModel 测试，覆盖协作 Boss -> 终局切换、终局技能命令通知链、P2 击败 P1 Boss 获胜，以及终局切换时重置即时开火冷却的行为。

#### 验证

- Windows + Qt 6.8.3 + MinGW 13.1.0：`cmake --build build-dev-current --config Debug` 构建成功。
- `ctest --test-dir build-dev-current -C Debug --output-on-failure` 结果为 `3/3 tests passed`。
- `cmake --build build-dev-current --config Release` 构建成功。
- `ctest --test-dir build-dev-current -C Release --output-on-failure` 结果为 `3/3 tests passed`。
- `build-dev-current\code\Release\survival_view_demo.exe --smoke` 已通过，`git diff --check` 仅报告现有 LF/CRLF 提示，无新增格式错误。

### 恢复前期刷怪密度

#### 已完成

- 将 Boss 前普通敌人的默认首刷时间、最短生成间隔和间隔缩短速度恢复为此前的 `0.8` 秒、`0.35` 秒和 `0.012`。
- 保留竞技场四边随机出生、运行时随机种子与测试固定种子配置，不再恢复原有固定中点出生方式。

#### 验证

- Windows + Qt 6.8.3 + MinGW 13.1.0：Debug 与 Release 的 `cmake --build build-dev-current --config <配置>` 均构建成功。
- 设置 Qt/MinGW 运行时 `PATH` 后，Debug 与 Release 的 `ctest --test-dir build-dev-current -C <配置> --output-on-failure` 均为 `3/3 tests passed`。

## 2026-07-14

### 前期刷怪密度与随机出生

#### 已完成

- 下调 Boss 前普通敌人的默认刷怪强度：首只敌人延后至 1.4 秒、最短生成间隔调整为 0.7 秒，并降低间隔缩短速度。
- 普通敌人现在从竞技场四边的随机位置出生，不再沿固定的四个中点循环；敌人类型轮换保持原有规则。
- `GameConfig` 新增随机出生开关与可选固定种子。实际游戏每次重开使用新的运行时种子，测试可关闭随机位置或指定种子重现实例。
- 新增模型测试覆盖随机边界出生与固定种子重开复现；ViewModel 刷怪通知测试改为显式测试参数，避免依赖默认平衡值。

#### 验证

- Windows + Qt 6.8.3 + MinGW 13.1.0：Debug 与 Release 的 `cmake --build build-dev-current --config <配置>` 均构建成功。
- 设置 Qt/MinGW 运行时 `PATH` 后，Debug 与 Release 的 `ctest --test-dir build-dev-current -C <配置> --output-on-failure` 均为 `3/3 tests passed`。
- Release `survival_view_demo --smoke` 已单独通过；Debug smoke test 由 Debug `ctest` 执行通过。

## 2026-07-14

### P1 淘汰后继续生存

#### 已完成

- 将失败结算规则调整为仅检查 `P2` 存活状态：`P1` 生命归零后不会再切换到失败阶段，`P2` 生命归零仍会立即失败。
- 已淘汰的 `P1` 停止处理移动输入和自动攻击；敌人原有的最近存活玩家选取逻辑会继续选择 `P2`。
- 新增模型测试覆盖 P1 淘汰后仍保持战斗阶段，以及 P2 淘汰后必定失败。

#### 验证

- Windows + Qt 6.8.3 + MinGW 13.1.0：Debug 与 Release 的 `cmake --build build-dev-current --config <配置>` 均构建成功。
- 设置 Qt/MinGW 运行时 `PATH` 后，Debug 与 Release 的 `ctest --test-dir build-dev-current -C <配置> --output-on-failure` 均为 `3/3 tests passed`。
- Release `survival_view_demo --smoke` 已单独通过；Debug smoke test 由 Debug `ctest` 执行通过。

## 2026-07-14

### Boss 扇形弹幕与蓄力冲锋

#### 已完成

- 为协作 Boss 增加三发扇形弹幕：按独立冷却向当前最近存活玩家发射，弹数与散射角均由 `GameConfig` 配置。
- 为 Boss 增加蓄力冲锋：按独立冷却锁定冲锋方向，在持续时间内以独立倍率高速移动；所有移动、弹道、伤害和冷却规则仍位于 `GameModel`。
- `EnemySnapshot` 新增只读 `isCharging` 状态，`GameHudViewModel` 将其转换为 Boss 冲锋状态文本，`GameWidget` 仅绘制金色冲锋外圈；View 未参与技能触发或结算。
- 新增模型测试验证扇形弹幕数量和冲锋加速，新增 ViewModel 测试验证冲锋状态可沿 Model -> ViewModel -> View 通知链到达 HUD。

#### 验证

- Windows + Qt 6.8.3 + MinGW 13.1.0：Debug 与 Release 的 `cmake --build build-dev-current --config <配置>` 均构建成功。
- 设置 Qt/MinGW 运行时 `PATH` 后，Debug 与 Release 的 `ctest --test-dir build-dev-current -C <配置> --output-on-failure` 均为 `3/3 tests passed`。
- Release `survival_view_demo --smoke` 已单独通过；Debug smoke test 由 Debug `ctest` 执行通过。

## 2026-07-14

### 双人协作 Boss 战

#### 已完成

- 新增 `bossFight` 和 `victory` 游戏阶段；生存时间达到 `GameConfig::bossAppearSeconds` 后停止常规刷怪并生成唯一 Boss。
- Boss 使用独立的半径、生命、移动、接触伤害、远程伤害、射速和弹速配置，仍由 `GameModel` 负责目标选择、移动、攻击、碰撞和结算。
- Boss 被击败后进入胜利状态；暂停与恢复会保留原本的普通战斗或 Boss 战阶段。
- 快照沿用稳定的 `EnemyType::boss` 跨层契约；HUD 显示 Boss 战和胜利状态，场景以红色绘制 Boss 及其生命条。
- 新增模型测试覆盖 Boss 出场与击败胜利，ViewModel 测试覆盖 Boss 阶段进入场景/HUD 的通知链。

#### 验证

- Windows + Qt 6.8.3 + MinGW 13.1.0：Debug 与 Release 的 `cmake --build build-dev-current --config <配置>` 均构建成功。
- 设置 Qt/MinGW 运行时 `PATH` 后，Debug 与 Release 的 `ctest --test-dir build-dev-current -C <配置> --output-on-failure` 均为 `3/3 tests passed`。
- Release `survival_view_demo --smoke` 已单独通过；Debug smoke test 由 Debug `ctest` 执行通过。

#### 已知限制

- 当前 Boss 被击败后直接胜利；`P1` 化身 Boss 的反转终局、独立技能键位和 PvP 结算留待下一阶段。

## 2026-07-14

### P2 专属经验与随机升级

#### 已完成

- 在跨层快照契约中新增经验球、玩家等级、经验进度、下级所需经验、当前基础属性和 `UpgradeType`；场景与 HUD 均只读取这些只读状态。
- 敌人死亡时在死亡位置生成经验球，只有 `P2` 碰撞时会拾取。每个经验球提供 1 点经验，`P1` 接触不会改变经验或属性。
- `P2` 首级需要 3 点经验，之后每级需求增加 2 点；升级后从伤害 `+1`、射速冷却乘以 `0.85`、移动速度 `+20` 中随机提升一项，并将当前伤害和射速实际应用到手动子弹。
- `GameConfig` 支持可选固定升级种子，默认使用运行时种子；重开会清除经验球、恢复 P2 成长属性并将随机引擎复位到本局初始状态。
- `GameWidget` 绘制发光经验球和 P2 头顶经验条，`GameHudViewModel` 显示 P2 等级、经验、属性和最近升级；拾取、升级和随机规则仍完全位于 Model。
- 新增模型测试覆盖经验球掉落与 P1/P2 拾取差异、升级属性变化、固定种子重开复现和成长状态重置；ViewModel 测试覆盖 P2 成长 HUD 文本。

#### 验证

- Windows + Qt 6.8.3 + MinGW 13.1.0：`cmake --build build-dev-current --config Debug` 和 `cmake --build build-dev-current --config Release` 均构建成功。
- 设置 Qt/MinGW 运行时 `PATH` 后，`ctest --test-dir build-dev-current -C Debug --output-on-failure` 与 Release 对应命令均为 `3/3 tests passed`。
- `build-dev-current\code\Debug\survival_view_demo.exe --smoke` 由 Debug `ctest` 执行通过；Release 同一可执行文件的 `--smoke` 已单独通过。

## 2026-07-14

### 使用 Qt signal/slot 统一 UI 属性通知

#### 已完成

- 使用具名 Qt 信号与槽替换自定义的 `PropertyTrigger` / `ViewPropertyId` 通知链。
- `GameSessionViewModel` 现在发出场景、HUD 和竞技场尺寸变更信号；场景和 HUD 投影 ViewModel 转发或派生各自面向展示的信号。
- `GameApp` 将 ViewModel 信号直接连接至 `MainWindow` 刷新槽；ViewModel 测试使用 `QSignalSpy` 验证通知链。
- 删除废弃的 `PropertyBinding` 源文件，并将 Qt signal/slot 记录为新增 View/ViewModel 通知的项目约定。

## 2026-07-14

### 双人协作生存模式

#### 已完成

- 将 `GameModel` 从单一 `P2` 状态扩展为按 `PlayerId` 管理的 P1/P2 双人状态和输入；重开时两名玩家分别出生于竞技场中心左右两侧。
- `P1` 使用 `WASD` 移动并以较慢射速自动锁定最近敌人；`P2` 使用方向键移动、鼠标瞄准和左键射击。
- 敌人接触攻击与远程攻击均选择最近存活玩家；远程子弹记录目标玩家，避免命中错误对象。任一玩家生命归零即进入失败状态。
- View 仅保存两套局部输入状态并发出带 `PlayerId` 的信号；`GameSessionViewModel` 转发命令至 Model。场景按玩家 ID 以不同颜色绘制 P1/P2，HUD 同时显示两人生命。
- 新增双人移动、P1 自动射击、远程敌人目标选择和双人重开模型测试，并更新 ViewModel 命令测试。

#### 验证

- Windows + Qt 6.8.3 + MinGW 13.1.0：`cmake --build build-dev-current --config Debug` 和 `cmake --build build-dev-current --config Release` 均构建成功。
- 在 `PATH` 包含 Qt/MinGW 运行时目录的环境中，Debug 与 Release 均执行 `ctest --test-dir build-dev-current -C <配置> --output-on-failure`，结果均为 `3/3 tests passed`。
- `survival_model_tests.exe` 通过 `11` 项模型测试；两种配置下的 `survival_view_demo --smoke` 均通过。

#### 已知限制

- 当前范围仅为双人协作生存，尚未加入经验/升级、Boss、反转终局或复活机制；协作阶段任一玩家死亡即失败。

### 恢复核心战斗闭环

#### 已完成

- 恢复由模型负责的追踪/远程敌人、按时间缩短间隔的刷怪、敌我子弹、接触伤害、玩家生命和失败阶段。
- 扩展敌人状态、弹道阵营、生命和战斗 HUD 快照字段；既有的 `Model -> ViewModel -> View` 通知链保持不变。
- 新增生成、子弹击杀和接触伤害致败的模型测试，以及 ViewModel 快照通知测试。

#### 验证

- `cmake --build build-dev-current --config Debug` 构建成功。
- `cmake --build build-dev-current --config Release` 构建成功。
- 在 `PATH` 包含 Qt/MinGW 运行时目录的环境中，`ctest --test-dir build-dev-current -C Debug --output-on-failure` 报告 `3/3 tests passed`。
- 相同的 Release 测试命令同样报告 `3/3 tests passed`。

#### 已知限制

- 当前为单人核心战斗闭环。经验/升级、Boss、本地双人和反转终局仍待实现，后续必须继续扩展 Model 和 ViewModel 层，而不能将规则加入 View。

## 2026-07-13

### 属性绑定改为课件 PropertyTrigger 形式

#### 已完成

- 撤销此前未提交的 `Q_PROPERTY` 绑定改动，按 `Slides/SJDXQcourseware-src/lesson2` 示例新增 `PropertyTrigger`、`ViewPropertyId` 与可取消订阅的通知 cookie。
- `GameSessionViewModel` 发布场景、HUD 和竞技场尺寸属性 ID；`GameSceneViewModel`、`GameHudViewModel` 订阅后转发各自的显示属性通知。
- `GameApp` 改为直接向 `MainWindow` 注入稳定的只读属性指针，并注册窗口通知回调；View 根据属性 ID 局部刷新，命令绑定继续使用 Qt signal/slot。
- 为 ViewModel 测试新增属性通知链路覆盖，验证场景、状态栏文本和暂停状态能到达订阅端。

#### 验证

- Windows + Qt 6.8.3 + MinGW 13.1.0：`cmake --build build-qt6-mingw1310 --config Debug` 成功。
- `ctest --test-dir build-qt6-mingw1310 -C Debug --output-on-failure` 通过 `3/3` 测试，包含属性通知链路测试和 GUI smoke test。
- `build-qt6-mingw1310\\code\\Debug\\survival_view_demo.exe --smoke` 成功启动并自动退出。

### 命令绑定统一为 Qt signal/slot

#### 已完成

- 移除 `MainWindow` 的 `std::function` 命令回调及其 setter；窗口现声明输入、暂停和重开请求信号。
- 将 `GameSessionViewModel::applyPlayerInput`、`togglePause` 与 `restart` 统一为 public slot；`PlayerInput` 以 const 引用传递。
- 在 `GameApp` 中通过 `QObject::connect` 建立 `MainWindow -> GameSessionViewModel` 的命令连接；App 仅负责装配和绑定，不承载游戏规则。
- 更新 MVVM 架构文档和需求文档，明确 Qt Widgets 的命令绑定统一使用 signal/slot。

#### 验证

- Windows + Qt 6.8.3 + MinGW 13.1.0：执行 `cmake --build build-qt6-mingw1310 --config Debug` 成功。
- 执行 `ctest --test-dir build-qt6-mingw1310 -C Debug --output-on-failure`，`3/3 tests passed`。
- 执行 `survival_view_demo.exe --smoke`，并启动交互式 Debug 游戏窗口，均成功。

### 课件复核后的 MVVM 规范修正

#### 已完成

- 通读 `Slides` 中三份课程 PDF、lesson1/lesson2/lesson3 的课件源文件，以及 lesson2 的示例工程；重点复核了 MVVM 的三种绑定、Model 与 ViewModel 的协作、MVFM 扩展和借用生命周期说明。
- 重写 `docs/mvvm-architecture.md`：以课件的“属性、命令、通知”三种绑定作为严格验收核心，并明确 `View` 不直接调用具体 `ViewModel` 实例方法。
- 删除“快照必须由 ViewModel 构建”和“跨层接口必须优先指针而非引用”两项过度限制。现在允许 ViewModel 在领域数据已可绘制时直接暴露/转发 Model 数据，并将引用、指针、回调统一按借用关系和生命周期审查。
- 明确 `common/` 可包含稳定的跨层通知/通用命令契约，但不得包含只被单层使用的规则或具体功能命令。
- 将仅被 `GameModel` 使用的 `clampToArena` 从 `common/Types.h` 收回 `GameModel.cpp` 的匿名命名空间，避免公共层承载单层规则辅助函数。

#### 验证

- 已重新静态核对当前 `GameModel`、各 `ViewModel`、`MainWindow`、`GameWidget`、`GameApp` 和 `GameLoop` 的依赖、三种绑定与析构顺序。
- 已对 `docs/mvvm-architecture.md` 执行 UTF-8 字节级检查。
- 已执行 `cmake --build build-qt6-mingw1310 --config Debug --target survival_model_tests`。
- 已执行 `build-qt6-mingw1310\code\Debug\survival_model_tests.exe`，结果为 `Passed 4 model tests.`。

#### 已知限制

- 本次发现的 `common/` 单层辅助函数问题已修正；后续新增公共类型时仍需按跨层实际使用情况审查。

### MVVM 命令归属与通知链调整

#### 已完成

- 以规范 UTF-8 中文重写 `docs/mvvm-architecture.md`，并纳入四项澄清后的项目规则：
  - 具体命令不得放在 `common/` 中。
  - 项目必须保持完整的 `Model -> ViewModel -> View` 通知链。
  - 原始键盘/鼠标输入状态属于 `view/`，不属于 `viewmodel/`。
  - 跨层绑定接口应优先使用指针而非引用。
- 删除 `code/common/Commands.h`，将命令归属移回具体的 `ViewModel` / `Model` 方法。
- 在 `code/model/GameModel.h` 新增模型观察者接口，使 `GameModel` 在状态变化后能主动通知 `GameSessionViewModel`。
- 重构 `GameSessionViewModel`，使其不再保存原始键鼠状态；它现在接收已整理的 `PlayerInput` 数据，并根据模型通知刷新自身状态。
- 重构 `GameWidget` 和 `MainWindow`，使其持有注入的 ViewModel 指针、在 View 层保存输入状态，并通过指针读取场景数据而不是将快照复制到控件中。
- 将 `GameApp` 简化回对象创建和依赖注入职责。

### View 不再包含 ViewModel 头文件

#### 已完成

- 移除 `code/view/MainWindow.*` 和 `code/view/GameWidget.*` 中剩余的 `view -> viewmodel` 直接头文件依赖。
- 新增 `code/view/ViewBindings.h`，作为 View 层本地的只读访问器和命令入口绑定契约，避免让 `view/` 了解具体 `ViewModel` 类。
- 将全部 `ViewModel -> View` 信号连接移回 `code/app/GameApp.cpp`，使 `app/` 成为唯一同时了解绑定两端的层。
- 更新 `docs/mvvm-architecture.md`，明确 `view/` 不得包含 `viewmodel/` 头文件，只能接收 App 绑定的只读属性、命令和通知入口。

#### 验证

- 已执行 `cmake --build build-qt6-mingw1310 --config Debug`。
- 已执行 `ctest --test-dir build-qt6-mingw1310 -C Debug --output-on-failure`。
- 测试结果：`3/3 tests passed`。

#### 验证

- 已执行 `cmake --build build-qt6-mingw1310 --config Debug`。
- 已执行 `ctest --test-dir build-qt6-mingw1310 -C Debug --output-on-failure`。
- 测试结果：`3/3 tests passed`。

### App/View/ViewModel 边界的 MVVM 绑定清理

#### 已完成

- 在一次中间迭代中，运行时绑定职责被收回至 `code/app/GameApp.cpp`，以分离装配与绘制逻辑；随后又按上文记录的指针注入方案进一步优化。
- 将 `GameSessionViewModel` 重构为面向游戏玩法的唯一源 ViewModel，负责投射模型状态并暴露命令；它现在持有供其余 UI 层使用的只读场景快照、HUD 快照和竞技场元数据。
- 将 `GameSceneViewModel` 和 `GameHudViewModel` 从可写缓存改为只读投影视图模型，它们观察 `GameSessionViewModel`，不再由其直接修改。
- 当时，`GameWidget` 和 `MainWindow` 切换为基于 setter 的场景刷新和注入命令；该设计后来已被删除 `code/common/Commands.h` 并改为指针注入的方案取代。
- 当时引入 `MoveIntent` 作为中间命令表示；它已连同放置在 `common/` 中的命令方案一起删除。
- 将暂停/继续的归属从 `GameSessionViewModel` 移至 `GameModel`，使游戏阶段位于领域层，而非由 ViewModel 层模拟。
- 更新 `code/tests/ViewModelTests.cpp`，以反映新的创建和绑定流程。
- 在 `code/tests/ModelTests.cpp` 中新增模型层暂停/继续回归测试。

#### 验证

- 已执行 `cmake --build build-qt6-mingw1310 --config Debug`。
- 已执行 `ctest --test-dir build-qt6-mingw1310 -C Debug --output-on-failure`。
- 测试结果：`3/3 tests passed`。

#### 已知限制

- `GameSessionViewModel` 现在是权威的玩法 ViewModel，而 `GameSceneViewModel` 和 `GameHudViewModel` 是轻量投影。这保持了当前最小演示范围和更清晰的 MVVM 边界，但尚未引入更大的 `GamePart` 组合对象。
- `docs/mvvm-architecture.md` 的乱码副本已在上文记录的后续调整中被重写的 UTF-8 版本替换。

### MVVM 框架重构为最小 P2 演示

#### 已完成

- 按照 `docs/mvvm-adjustment-plan.md` 的方向，对当前程序框架做了第一轮实际重构，将功能范围主动收缩为仅支持 `P2` 的移动与射击。
- 简化了 `Model`，移除了当前代码基线中的双人、敌人、Boss、掉落和成长逻辑，仅保留单角色位置更新、瞄准方向、子弹生成与生命周期管理。
- 将旧的单一 `GameViewModel` 拆分为：
  - `GameSessionViewModel`
  - `GameSceneViewModel`
  - `GameHudViewModel`
- 新增 `GameLoop`，由 `app` 层统一持有 `QTimer` 并推进帧更新，不再由 `MainWindow` 驱动游戏循环。
- 调整 `GameApp` 为真正的组合根：负责创建 `Model`、各类 `ViewModel`、`GameLoop` 和 `MainWindow`，并建立依赖注入与绑定关系。
- 调整 `MainWindow` 为纯 View 容器：不再创建 `ViewModel` 或 `QTimer`，只负责键盘输入映射、状态栏/标题绑定和控件装配。
- 调整 `GameWidget` 为只依赖 `GameSceneViewModel` 的绘制视图，并通过信号把鼠标瞄准与开火请求发回上层，不再直接调用会话控制器命令。
- 重写了 `ModelTests` 和 `ViewModelTests`，使测试与当前最小功能范围及新 MVVM 结构保持一致。
- 将 `build-qt6-mingw1310\\code\\Debug` 再次补齐为可运行目录，新增 `Qt6Test.dll` 以支持新的 `survival_viewmodel_tests.exe` 直接运行。
- 在 `docs/mvvm-architecture.md` 中补充当前 `mvvm` 最小框架分支反馈，明确该分支是架构基线而非完整玩法回归，并记录后续接回功能时需要守住的 App 装配、Snapshot、命令绑定和 View 依赖边界。

#### 验证

- 已执行 `cmake -S . -B build-qt6-mingw1310 -G "Ninja Multi-Config" -DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\mingw_64 -DCMAKE_IGNORE_PREFIX_PATH=D:\anaconda3\Library -DCMAKE_CXX_COMPILER=C:\Qt\Tools\mingw1310_64\bin\g++.exe`
- 已执行 `cmake --build build-qt6-mingw1310 --config Debug`
- 已执行 `ctest --test-dir build-qt6-mingw1310 -C Debug --output-on-failure`
- `ctest` 结果为 `3/3 tests passed`
- 已执行 `build-qt6-mingw1310\code\Debug\survival_view_demo.exe --smoke`

#### 已知限制

- 当前代码基线是“为校正 MVVM 框架而主动收缩后的最小演示”，不包含旧版本中的双人协作、敌人、Boss 或局内成长。
- 后续若要恢复复杂玩法，应优先在现有 `GameSessionViewModel / GameSceneViewModel / GameHudViewModel` 架构上逐步扩展，而不是把规则、输入和绘制重新耦合回 `View` 层。

### MVVM 框架问题分析与调整方案

#### 已完成

- 分析了当前 `app / view / viewmodel / model` 的实际依赖关系，确认当前实现虽然已经具备 `Model`、`ViewModel` 和 `snapshotChanged` 通知，但仍存在 `View` 直接依赖具体 `GameViewModel`、缺少属性绑定与指令绑定、以及 `app` 组合根职责缺失等问题。
- 新增文档 `docs/mvvm-adjustment-plan.md`，系统整理了当前架构问题、目标 MVVM 结构、属性绑定方案、指令绑定方案、推荐类拆分以及分阶段落地步骤。
- 在方案中明确了后续调整重点不是推翻现有 `GameModel`，而是优先收回 `app` 的装配职责、拆小当前 `GameViewModel`、缩小 `View` 依赖面，并把窗口标题、状态栏、暂停状态和场景刷新等改为标准化绑定。

#### 验证

- 已人工检查以下文件中的当前依赖与职责分布：
  - `code/app/GameApp.h`
  - `code/app/GameApp.cpp`
  - `code/view/MainWindow.h`
  - `code/view/MainWindow.cpp`
  - `code/view/GameWidget.h`
  - `code/view/GameWidget.cpp`
  - `code/viewmodel/GameViewModel.h`
  - `code/viewmodel/GameViewModel.cpp`
  - `code/common/GameSnapshot.h`
  - `code/model/GameModel.h`
- 本次仅新增架构方案文档，未修改运行逻辑，未重新执行构建和测试。

#### 已知限制

- 当前文档给出的是“严格按 MVVM 校正现有代码”的落地方案，还没有同步完成对应代码重构；后续真正实施时，需要按文档中的分步顺序推进，避免一次性大范围改动导致 Demo 中断。
- 当前属性绑定已按课件示例落实为 `PropertyTrigger + ViewPropertyId + 属性指针`；Qt Widgets 仅用于 View 与命令 signal/slot，不使用 `Q_PROPERTY` 作为属性绑定机制。

### 补充 Windows Qt6 编译运行文档

#### 已完成

- 在 `README.md` 中新增“快速编译运行”章节，补充了新同学拿到仓库后最短路径的 Windows 编译、运行和验证命令。
- 在 `docs/environment.md` 中补充了当前项目的可执行目标说明，以及一套已经实机验证通过的 Windows Qt 6 构建方案。
- 记录了实际验证通过的工具链组合：`Qt 6.8.3 + Qt 官方 MinGW 13.1.0 + Ninja Multi-Config + CMake 4.3.2`。
- 补充了使用 `aqtinstall` 安装 Qt 6 与配套 MinGW、通过 `CMAKE_PREFIX_PATH` 和 `CMAKE_CXX_COMPILER` 显式指定 Qt/编译器路径、以及通过临时 `PATH` 运行程序的步骤。
- 修正了 `docs/environment.md` 中“源码树仍为空模板”的过期描述，改为与当前仓库实际状态一致。

#### 验证

- 已执行 `cmake -S . -B build-qt6-mingw1310 -G "Ninja Multi-Config" -DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\mingw_64 -DCMAKE_IGNORE_PREFIX_PATH=D:\anaconda3\Library -DCMAKE_CXX_COMPILER=C:\Qt\Tools\mingw1310_64\bin\g++.exe`
- 已执行 `cmake --build build-qt6-mingw1310 --config Debug`
- 已执行 `ctest --test-dir build-qt6-mingw1310 -C Debug --output-on-failure`
- 已执行 `build-qt6-mingw1310\code\Debug\survival_view_demo.exe --smoke`

#### 已知限制

- 当前文档里只有 Windows + Qt 6 的 GUI 实机验证流程是完整闭环；Linux / WSL 侧虽然已有基础 C++/CMake 环境说明，但 Qt 6 GUI 仍需要组内补一条实际编译运行记录。
- 当前 Windows 文档采用的是 Qt 官方 `aqtinstall` 路线，后续如果团队改为统一走 `vcpkg` 或 Visual Studio/MSVC，需要同步更新文档中的安装方式和 `CMake` 参数。

## 2026-07-10

### 敌人绕障与 Boss 脱困修正

#### 已完成

- 重构了 `GameModel` 中的敌人绕障逻辑，避免敌人只会沿目标直线硬顶掩体，导致长期贴墙缓慢滑动。
- 新增基于方向采样的局部转向与短时脱困逻辑，让战士、远程敌人和 Boss 在矩形障碍附近能更主动地选择绕行方向。
- 调整了 Boss 冲锋的碰撞处理：当冲锋被障碍明显阻断时，会提前结束本次冲锋，而不是整段时间都沿墙体磨蹭。
- 为普通敌人绕掩体追击和 Boss 绕掩体持续推进补充了模型回归测试，并与之前的障碍碰撞测试一起覆盖。

#### 验证

- 已执行 `cmake --build build-direct-run --target survival_model_tests`
- 已执行 `build-direct-run\code\survival_model_tests.exe`
- 已执行 `cmake --build build-direct-run --target survival_viewmodel_tests`
- 已执行 `build-direct-run\code\survival_viewmodel_tests.exe`
- 已重新构建 `survival_view_demo`
- 已执行 `build-direct-run\code\survival_view_demo.exe --smoke`

#### 已知限制

- 当前仍然是局部转向，不是完整寻路。如果后续地图变成更窄的走廊、迷宫或多层包围结构，单靠角度采样会逐渐不稳定，届时更适合补 waypoint 或 navmesh 级别的路径系统。

### Boss 视线与隔墙感知调整

#### 已完成

- 调整了 Boss 的目标感知逻辑：只有在与玩家之间没有掩体阻挡时，Boss 才会刷新玩家的实时位置，避免隔墙精确跟随玩家走位。
- 为 Boss 增加了短时“已观察目标位置”记忆和较低频率的搜索点更新，使其在失去视线后仍会做有限搜索，但不会持续透视玩家当前位置。
- 将 Boss 的远程弹幕、冲锋和近距离踩地板触发条件绑定到视线判定，避免隔墙直接起手高压技能。
- 补充了“隔墙不再直接开火”和“隔墙不再直接冲锋”的模型回归测试。

#### 验证

- 已执行 `cmake --build build-direct-run --target survival_model_tests`
- 已执行 `build-direct-run\code\survival_model_tests.exe`，结果为 `Passed 27 model tests.`
- 已执行 `cmake --build build-direct-run --target survival_viewmodel_tests`
- 已执行 `build-direct-run\code\survival_viewmodel_tests.exe`
- 已重新构建 `survival_view_demo`
- 已执行 `build-direct-run\code\survival_view_demo.exe --smoke`

#### 已知限制

- 当前 Boss 在失去视线后仍会按较低频率推进到搜索点，因此仍保留一定压迫感；如果后续希望进一步降低难度，可以继续缩短记忆时间，或让搜索点带更大的随机偏移。

### 默认地图简化为四角掩体

#### 已完成

- 将默认地图从中部多块掩体布局调整为“四角各一块掩体”的简化方案，移除了中路和中部区域容易形成 Boss 卡位的狭窄缝隙。
- 保留中央开阔战斗区，减少玩家利用双墙夹缝无风险消耗 Boss 的情况，同时继续保留四角绕掩体和躲弹幕的基础战术空间。
- 将依赖旧中部掩体坐标的模型测试统一迁移到新的四角布局，包括玩家撞墙、子弹拦截、Boss 视线判定以及普通敌人与 Boss 的绕障推进测试。

#### 验证

- 已执行 `cmake --build build-direct-run --target survival_model_tests`
- 已执行 `build-direct-run\code\survival_model_tests.exe`，结果为 `Passed 27 model tests.`
- 已执行 `cmake --build build-direct-run --target survival_viewmodel_tests`
- 已执行 `build-direct-run\code\survival_viewmodel_tests.exe`
- 已重新构建 `survival_view_demo`
- 已执行 `build-direct-run\code\survival_view_demo.exe --smoke`

#### 已知限制

- 当前四角掩体布局更适合 Boss 战稳定性，但地图的局部变化会比之前少一些；如果后续想增加地形层次，建议优先加大块掩体或危险区，而不是重新引入中路窄缝。

### Boss 隔角搜索修正

#### 已完成

- 调整了 Boss 在失去视线后的搜索目标刷新策略，不再只朝当前朝向前方推进一个很短的搜索点。
- 改为在隔墙状态下按较低频率刷新“带侧向偏移的搜索目标”，让 Boss 能在墙角和掩体拐角附近继续尝试绕行，而不是必须等玩家重新进入视野才恢复移动。
- 保留了此前对 Boss 视线的限制：隔墙时仍不会直接远程开火、直接冲锋或依靠实时透视逐帧锁定玩家当前位置。
- 新增“Boss 在障碍物拐角附近保持搜索推进”的模型回归测试。

#### 验证

- 已执行 `cmake --build build-direct-run --target survival_model_tests`
- 已执行 `build-direct-run\code\survival_model_tests.exe`，结果为 `Passed 28 model tests.`
- 已执行 `cmake --build build-direct-run --target survival_viewmodel_tests`
- 已执行 `build-direct-run\code\survival_viewmodel_tests.exe`
- 已重新构建 `survival_view_demo`
- 已执行 `build-direct-run\code\survival_view_demo.exe --smoke`

#### 已知限制

- 当前 Boss 在失去视线后仍然会根据搜索目标选择一侧尝试包抄，因此压迫感还在；如果后续仍觉得过强，可以继续缩短隐藏状态下的目标记忆时间，或进一步减小侧向偏移幅度。

### Boss 丢失视野后的主动搜索增强

#### 已完成

- 调整了 Boss 在掩体遮挡状态下的搜索目标生成方式，不再只依赖单一短距离记忆点。
- 新增围绕玩家周边的多个候选搜索点采样，并结合当前绕行偏好选择更适合的搜索目标，使 Boss 在玩家静止躲在墙另一面时也会继续主动搜寻。
- 保留了此前的限制：Boss 在丢失视线时仍不会直接透视开火、透视冲锋或实时锁定玩家当前位置。
- 新增“玩家静止在墙体另一面时 Boss 仍继续搜索”的模型回归测试。

#### 验证

- 已执行 `cmake --build build-direct-run --target survival_model_tests`
- 已执行 `build-direct-run\code\survival_model_tests.exe`
- 已执行 `cmake --build build-direct-run --target survival_viewmodel_tests`
- 已执行 `build-direct-run\code\survival_viewmodel_tests.exe`
- 已重新构建 `survival_view_demo`
- 已执行 `build-direct-run\code\survival_view_demo.exe --smoke`

#### 已知限制

- 当前 Boss 的搜索仍然属于局部策略，不是完整寻路；如果后续地图继续增加复杂墙体结构，建议补充更明确的导航层而不是继续堆局部规则。

### Boss 墙角抖动与卡角修正

#### 已完成

- 修正了 Boss 绕障偏好的更新方式，不再根据世界坐标中的上下方向切换偏好，而是改为依据“相对当前追击方向的左绕/右绕”来保持同一侧绕行。
- 调整了隐藏目标搜索的稳定性：Boss 在失去视野后会更久地保持当前搜索点，避免在墙角附近因为轻微碰撞就连续换边、来回抖动。
- 强化了搜索点选择的连续性，给与当前搜索路线更接近的候选点更高权重，降低 Boss 在同一障碍物角落反复折返的概率。
- 适度放宽了 Boss 触发“卡住后翻边”的阈值，减少刚碰墙就立即反向，导致原地抖动的问题。
- 在此基础上继续将隐藏追踪改为“先识别实际挡住 Boss 与玩家之间的那块墙，再优先选择稳定的外角作为绕行点”，避免 Boss 在墙另一侧左右横移。
- 进一步把首段绕墙改为固定优先级的稳定角点，而不是每帧重新做局部竞争打分，降低了 Boss 与玩家同时静止、或 Boss 贴着墙面来回挪动的概率。
- 补强了两类模型回归场景：Boss 在掩体拐角持续推进，以及玩家静止躲在墙另一侧时 Boss 仍会主动完成绕行搜索。

#### 验证

- 已执行 `cmake --build build-direct-run --target survival_model_tests`
- 已执行 `build-direct-run\code\survival_model_tests.exe`，结果为 `Passed 29 model tests.`
- 已执行 `build-direct-run\code\survival_viewmodel_tests.exe`
- 已执行 `build-direct-run\code\survival_view_demo.exe --smoke`

#### 已知限制

- 当前方案仍属于局部避障增强，不是完整寻路；在现有四角掩体地图下应更稳定，但如果后续重新引入更复杂、连续的窄通道结构，仍建议补充 waypoint 或 navmesh 级别的导航层。

### 可破坏障碍与 Boss 拆墙追击

#### 已完成

- 将默认地图中的障碍物改为可破坏对象，在 `Model / Snapshot / View` 中补充了障碍生命值数据，并在视图层加入了随耐久下降而增强的受损裂纹绘制。
- 实现了子弹破坏墙体的基础规则：普通子弹会持续削减障碍耐久，默认约需 `7` 发左右才能打掉一块掩体。
- 实现了 Boss 冲撞破墙：当冲撞被墙体拦停时，会对最近阻挡障碍结算更高的破坏伤害，默认约 `2` 次即可撞碎一块墙。
- 调整了 Boss 丢失视野后的行为：当玩家被墙遮挡一段时间且冲撞冷却完毕时，Boss 会以一定概率主动发起“盲冲”拆墙，而不只是继续在墙边绕行或横移。
- 补充了 `3` 个模型回归测试，覆盖“持续射击可拆墙”“Boss 冲撞可拆墙”“Boss 丢失视野后拆墙并恢复追击压力”三类场景。

#### 验证

- 已执行 `cmake --build build-direct-run --target survival_model_tests`
- 已执行 `build-direct-run\code\survival_model_tests.exe`，结果为 `Passed 32 model tests.`
- 已执行 `cmake --build build-direct-run --target survival_viewmodel_tests`
- 已执行 `build-direct-run\code\survival_viewmodel_tests.exe`
- 已执行 `cmake --build build-direct-run --target survival_view_demo`
- 已执行 `build-direct-run\code\survival_view_demo.exe --smoke`

#### 已知限制

- 当前障碍物仍是整块瞬时销毁，不包含分阶段碎块碰撞、掉落残骸或专门的碎墙音效；如果后续要继续强化反馈，可以再补局部破损贴图、碎片特效和更明确的音画提示。

### 默认墙体耐久上调

#### 已完成

- 将默认墙体耐久从 `7` 提高到 `12`，让四块掩体在普通流程里不至于过早被玩家火力清空，更容易撑到 Boss 战阶段。
- 保留了此前的拆墙思路：普通子弹仍然能慢慢磨掉墙体，但明显比之前更慢；Boss 冲撞依旧能在大约 `2` 到 `3` 次内撞开一块墙。
- 将拆墙相关模型测试改为显式设置测试专用耐久值，避免真实默认平衡调整后把回归测试误伤成失败。

#### 验证

- 已执行 `cmake --build build-direct-run --target survival_model_tests`
- 已执行 `build-direct-run\code\survival_model_tests.exe`，结果为 `Passed 32 model tests.`

#### 已知限制

- 当前只提高了默认墙体血量，没有针对不同墙体单独区分材质和耐久；如果后续想做更丰富的地图层次，可以再拆成“薄墙 / 厚墙 / Boss 专用可破坏墙”等不同档位。

## 2026-07-09

### Boss 战阶段重构

#### 已完成

- 重构 `GameModel` 中的 Boss 战流程：Boss 出场后拥有 `1s` 无敌时间，并立即释放一次开场环形弹幕，避免玩家在登场瞬间直接站桩输出击杀。
- 提高 `bossHealth` 基线，并新增按玩家平均等级缩放的生命值配置；同时为 Boss 增加开场无敌、护盾阶段、冲锋、踩地板等内部状态字段与快照字段。
- 将 Boss 血量阈值改为 `75% / 50% / 25%` 三段式阶段切换；每次触发阈值时，Boss 进入护盾召唤阶段，血量锁定在当前阈值，必须先清理召唤物才能继续攻击本体。
- 为 Boss 新增中近距离压制技能：中距离可触发冲锋，近距离可触发踩地板范围伤害；同时保留远距离扇形弹幕，使不同站位都需要处理对应压力。
- 调整自动瞄准逻辑：当 Boss 处于开场无敌或护盾阶段时，玩家自动瞄准会优先锁定可受伤的小怪，避免子弹持续浪费在不可受伤的 Boss 身上。
- 扩展 `GameWidget` 的 Boss 可视化提示，为无敌、护盾、冲锋和新冲击特效增加绘制反馈，便于实机观察 Boss 当前阶段。
- 扩充 `ModelTests.cpp`，新增 Boss 开场无敌、血量缩放、护盾锁血、召唤阶段、踩地板和冲锋等回归测试，覆盖本次重构的核心规则。

#### 验证

- 已执行 `cmake --build build-direct-run`
- 已执行 `build-direct-run\code\survival_model_tests.exe`，结果为 `Passed 17 model tests.`
- 已执行 `build-direct-run\code\survival_viewmodel_tests.exe`
- 已执行 `build-direct-run\code\survival_view_demo.exe --smoke`

#### 已知限制

- 当前 Boss 的开场无敌、护盾阶段和技能预警仍以代码绘制提示为主，后续如果接入正式 UI/特效资源，建议补更明显的地面预警圈、阶段文案和音效反馈。

### 非对称双人玩法与背刺终局实现

#### 已完成

- 将双人玩法从“Boss 后玩家对玩家”改为“`P1` 前期助战、`P2` 主成长，Boss 击败后 `P1` 背刺并化身终局 Boss”的非对称结构。
- 调整 `Model` 输入契约与状态快照，新增了玩家角色形态、鼠标瞄准方向和终局 Boss 技能输入，支撑 `P2` 手动瞄准与 `P1` 终局技能释放。
- 实现 `P1` 前期自动追踪支援射击、禁止常规升级，以及经验由助战者拾取时优先转给 `P2` 的规则。
- 实现终局阶段切换：清场、重置站位、将 `P1` 转换为高血量大体型 Boss，并为 `P1` 接入弹幕、天降火球、召唤小兵三类技能入口。
- 更新 `View` 与 `ViewModel` 输入映射：`P2` 使用鼠标控制射击方向并通过左键开火，`P1` 在终局阶段使用 `Q/E/F` 触发 Boss 技能；HUD 与状态文案同步改为反转终局表述。
- 重写关键模型测试，覆盖了 Boss 后反转终局切换、`P1` 不升级但经验可转给 `P2`、以及 `P1` 终局技能能对 `P2` 形成有效压力等新规则。

#### 验证

- 已执行 `cmake --build build-dev-vs-merge --config Debug`
- 已执行 `ctest --test-dir build-dev-vs-merge -C Debug --output-on-failure`
- `ctest` 结果为 `3/3 tests passed`

#### 已知限制

- 当前 `P1` 终局 Boss 的三类技能已经可用，但表现层仍以基础图形和弹道效果为主，后续还可以继续补演出和更明显的技能前摇提示。
- 单人模式目前保留了较保守的自动瞄准备选逻辑，主要是为了不破坏现有单人测试与演示闭环；如果后续单人模式也要完全切到鼠标瞄准，需要再单独统一交互方案。

### 玩法方案改版与文档同步

#### 已完成

- 将项目主方案从“Boss 后最终 PvP”调整为“`P1` 前期助战、`P2` 主成长，击败 Boss 后 `P1` 背刺并化身终局 Boss”的非对称反转结构。
- 明确双人输入方案：`P1` 使用 `WASD`，前期子弹自动追踪且不参与升级；`P2` 使用方向键移动并通过鼠标控制射击方向，作为前期唯一主成长角色。
- 在 `README.md`、`docs/requirements.md`、原 `docs/environment.md`、原 `docs/environment-checklist.md` 和 `docs/team-assignment.md` 中同步更新了玩法定位、控制方案、终局结构和协作分工说明。
- 为终局阶段补充文档约束：`P1` 的 Boss 形态需要独立技能键，并以弹幕、天降火球、召唤小兵等技能作为目标能力范围。

#### 当前决策

- 终局设计不再追求键位公平，而是主动采用剧情反转式的非对称对抗。
- 前期成长与经验收益优先集中到 `P2`，`P1` 作为助战者保留存在感，但不进入常规升级循环。
- 如果开发周期不足，优先保留“双人生存 + Boss 协作 + 角色反转切换”，再补 `P1` Boss 技能数量和表现细节。

#### 待确认

- `P1` 在终局 Boss 形态下的默认技能键位。
- 转阶段时是否清场、重置双方位置，或为 `P2` 提供回血/补给。
- `P2` 是否需要纯键盘瞄准的后备方案，以便在没有可用鼠标时仍可演示。

#### 验证

- 已执行 `python C:\Users\Administrator\.codex\skills\utf8-chinese-doc-guard\scripts\check_utf8.py README.md`
- 已执行 `python C:\Users\Administrator\.codex\skills\utf8-chinese-doc-guard\scripts\check_utf8.py docs\requirements.md`
- 已执行 `python C:\Users\Administrator\.codex\skills\utf8-chinese-doc-guard\scripts\check_utf8.py docs\dev-log.md`

### 经验球显示与 PvP 规则调整

#### 已完成

- 保留敌人死亡后生成经验拾取物的现有 `Model` 逻辑，并在 `GameWidget` 中补上发光经验球绘制，让掉落物能在怪物死亡位置直接可见。
- 为 `PlayerSnapshot` 增加 `experienceToNextLevel`，在玩家头顶血条下方新增白色经验条，同时在 HUD 中显示 `XP 当前值/升级所需值`。
- 将双人 PvP 从限时模式改为“直到一方死亡才结束”，移除了倒计时触发胜负的结算路径，并将界面提示改为持续决斗模式。
- 新增 `testPvpDoesNotTimeoutBeforeDeath` 模型回归测试，覆盖“PvP 在超过原定时长后仍持续，直到真正击杀”为止的规则。

#### 验证

- 已执行 `cmake --build build-dev-vs-merge --config Debug`
- 已执行 `ctest --test-dir build-dev-vs-merge -C Debug --output-on-failure`
- 已执行 `build-dev-vs-merge\code\Debug\survival_view_demo.exe --smoke`

### 战斗判定与血条修复

#### 已完成

- 将 `GameViewModel` 从 mock 逻辑切换为直接驱动 `GameModel`，GUI demo 现在复用真实的子弹命中、敌我接触伤害、Boss/PvP 切换和拾取规则。
- 为 `EnemySnapshot` 补充 `maxHealth`，并在 `GameWidget` 中为玩家与敌人绘制血条，同时在 HUD 显示玩家生命、等级和 PvP 倒计时。
- 补充 `ViewModelTests::contactDamageUpdatesSnapshot` 回归测试，覆盖“敌人接触玩家后生命下降”的快照同步场景。

#### 验证

- 已执行 `cmake --build build-dev-vs-merge --config Debug`
- 已执行 `ctest --test-dir build-dev-vs-merge -C Debug --output-on-failure`
- 已执行 `build-dev-vs-merge\code\Debug\survival_view_demo.exe --smoke`

#### 已知限制

- 当前血条仍是代码绘制的占位样式，后续如果接入正式 UI 资源，需要再统一视觉风格。

### 移动按键偶发失灵修复

#### 原因分析

- 原实现的 `GameViewModel::setMovementPressed()` 只记录 `moveX/moveY` 当前数值，没有分别记录 `W/S/A/D` 或方向键各自是否按下。
- 当玩家先按住一个方向、再按住相反方向、最后松开后按下的那个键时，旧逻辑会把整条轴直接清零，导致剩下那个仍然按住的键失效，看起来像“移动过程中偶尔按键失灵”。

#### 已完成

- 将输入处理改为“每个方向键分别记录状态，再汇总计算 `moveX/moveY`”。
- 保留原有 `MainWindow -> GameViewModel -> GameModel` 接口，不影响现有按键映射和战斗逻辑。
- 新增回归测试 `oppositeDirectionReleaseKeepsRemainingDirection`，覆盖“先按上、再按下、松开下后仍继续向上移动”的场景。

#### 验证

- 已执行 `cmake --build build-dev-vs-merge --config Debug`
- 已执行 `ctest --test-dir build-dev-vs-merge -C Debug --output-on-failure`
- 已执行 `build-dev-vs-merge\code\Debug\survival_view_demo.exe --smoke`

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

### 成员 B：ViewModel 与 GUI 最小闭环

#### 已完成

- 新建 [code/viewmodel/GameViewModel.h](/C:/Users/Administrator/Desktop/project/code/viewmodel/GameViewModel.h) 和 [code/viewmodel/GameViewModel.cpp](/C:/Users/Administrator/Desktop/project/code/viewmodel/GameViewModel.cpp)，完成成员 B 当前阶段可独立推进的 `ViewModel` 最小实现：
  - 提供按玩家 ID 区分的移动输入与射击输入入口。
  - 提供暂停、重开和 `tick` 推进接口。
  - 提供可直接给 `View` 消费的只读快照。
  - 在缺少真实 `Model` 接口的情况下，先用 `mock snapshot + stub command` 驱动界面流程。
- 新建 [code/view/GameWidget.h](/C:/Users/Administrator/Desktop/project/code/view/GameWidget.h) 和 [code/view/GameWidget.cpp](/C:/Users/Administrator/Desktop/project/code/view/GameWidget.cpp)，完成最小游戏画布：
  - 使用 `QPainter` 绘制玩家、敌人、子弹、边界和 HUD。
  - 根据 `ViewModel` 快照刷新显示。
- 新建 [code/view/MainWindow.h](/C:/Users/Administrator/Desktop/project/code/view/MainWindow.h) 和 [code/view/MainWindow.cpp](/C:/Users/Administrator/Desktop/project/code/view/MainWindow.cpp)，完成最小窗口与输入映射：
  - `P1`: `WASD + Space`
  - `P2`: `方向键 + Enter`
  - `P`: 暂停
  - `R`: 重开
- 新建 [code/app/GameApp.h](/C:/Users/Administrator/Desktop/project/code/app/GameApp.h)、[code/app/GameApp.cpp](/C:/Users/Administrator/Desktop/project/code/app/GameApp.cpp) 和 [code/main.cpp](/C:/Users/Administrator/Desktop/project/code/main.cpp)，完成 GUI 演示程序入口。
- 新建 [code/tests/ViewModelTests.cpp](/C:/Users/Administrator/Desktop/project/code/tests/ViewModelTests.cpp)，补了成员 B 侧的可重复测试，覆盖：
  - 输入驱动玩家移动。
  - 暂停后 `tick` 不推进。
  - 重开恢复初始状态。
  - 射击后生成子弹。
- 为 GUI 演示程序补充 `--smoke` 自动退出模式，便于做无人工干预的启动烟测。

### 已完成

- 通读 `README.md`、`team_rule.md`、`docs/requirements.md`、`docs/environment.md`、`docs/environment-checklist.md`、`docs/dev-log.md` 和 `docs/SJ-26-notes.md`，重新梳理当前项目约束。
- 新增 `docs/team-assignment.md`，为三人小组制定了贴合当前两周计划的分工方案。
- 分工方案按 `Model`、`ViewModel/View`、`工程集成/文档/资源` 三个主责面拆分，并明确了阶段目标、接口边界和平台验证责任。
- 审查现有分工中的串行依赖，将 `docs/team-assignment.md` 重构为“共享契约优先 + 三条并行主线 + 显式依赖标记”的版本。
- 在分工文档中补充了强依赖/中依赖/弱依赖说明，并为 `ViewModel` 接真实 `Model`、双人同屏、Boss 后 PvP 等难拆任务增加了降依赖措施。

### 当前决策

- 当前成员 A 主线优先保证“无 Qt、无窗口也能完整推进规则和测试”，方便成员 B 先接快照、成员 C 先做工程装配。
- 当前成员 B 主线先围绕 `ViewModel + View + 输入映射 + GUI 烟测` 搭最小闭环，不等待完整 `Model` 接入。
- 共享契约先冻结字段名和语义，不急着把升级菜单、Buff 选择、资源路径等后续内容提前塞进 `common/`。
- 测试先使用自带轻量断言程序，避免当前阶段因为第三方测试框架选择阻塞主线；后续团队如果统一 `doctest`、`catch2` 或 `gtest`，可以再平滑替换。
- 考虑到本机现有 Qt 安装来自 Anaconda，且是 MSVC 工具链版本，成员 B 的 Windows GUI 构建使用 Visual Studio 2022 Build Tools，而不是 MinGW `g++`。
- 为了不把项目锁死在当前机器，顶层 CMake 保留 `Qt5/Qt6` 兼容查找写法；如果环境里没有 Qt，则自动跳过 GUI 目标，只保留模型层。
- 三人分工优先围绕里程碑依赖安排，而不是平均拆功能点。
- 至少一人负责 Linux/WSL 构建与 Model 测试，至少一人负责 Windows GUI 构建与交互烟测。
- 文档、资源和最终演示整理由专人持续维护，不放到最后集中补。
- 为了尽量独立开发，优先冻结 `common/` 最小共享契约，再让 `Model`、`ViewModel/View`、`app/工程集成` 三条线并行推进。

### 下一步

- 继续补成员 A 侧的细化规则，例如多种敌人、更多掉落/成长、Boss 行为差异与更明确的 PvP 倒计时展示字段。
- 将当前 `mock snapshot` 替换成成员 A 的真实 `Model` 快照来源，尽量保持现有输入映射和绘制层接口不变。
- 继续补 HUD、失败/胜利提示、Boss/PvP 状态展示和更细的双人同屏界面。
- 在至少一台正式 Windows 开发机和一台 Linux/WSL 环境上补充 GUI 构建/运行记录。
- 由组内先确认最小共享契约，包括命令、快照结构、状态枚举和目录约定。
- 将 `docs/team-assignment.md` 中的“成员 A/B/C”替换为真实姓名。
- 按新的并行工作流先推进 `CMake + Qt + MVVM` 最小闭环。

### 验证

- 已执行 `cmake -S . -B build-member-a -G Ninja`。
- 已执行 `cmake --build build-member-a`。
- 已执行 `ctest --test-dir build-member-a --output-on-failure`，结果为 `1/1 tests passed`。
- 已执行 `cmake -S . -B build-member-b-vs-clean -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH=D:\anaconda3\Library`。
- 已执行 `cmake --build build-member-b-vs-clean --config Debug`。
- 已生成 [build-member-b-vs-clean/code/Debug/survival_view_demo.exe](/C:/Users/Administrator/Desktop/project/build-member-b-vs-clean/code/Debug/survival_view_demo.exe)。
- 已生成 [build-member-b-vs-clean/code/Debug/survival_viewmodel_tests.exe](/C:/Users/Administrator/Desktop/project/build-member-b-vs-clean/code/Debug/survival_viewmodel_tests.exe)。
- 已执行 `survival_viewmodel_tests.exe`，程序正常返回。
- 已执行 `survival_view_demo.exe --smoke`，程序可启动并自动退出，用于最小 GUI 烟测。
- 相关 Markdown 文件按 UTF-8 流程写入，后续需做编码检查。

### 双人 Boss 战平衡与随机刷怪调整

#### 已完成

- 调整 Boss 目标选择逻辑，使普通 Boss 阶段会同时把 `P1` 和 `P2` 都视为有效攻击目标，不再主要盯住鼠标操作者 `P2`，降低单人承伤失衡问题。
- 将 `P1` 在终局阶段变为 Boss 后的体型改回与 `P2` 相同的普通玩家半径，避免因为碰撞体积过大导致近身对抗天然吃亏。
- 修改双人前期成长规则：`P1` 现在在变成终局 Boss 之前可以正常拾取经验并升级，不再默认把自己拾取到的经验转给 `P2`。
- 保留 `P1` 作为前期支援角色的自动攻击节奏，但将该逻辑与“是否可升级”解耦，避免开放升级后把支援射速意外改坏。
- 将 `P1` 在终局 Boss 阶段的三个技能键位从 `Q / E / F` 调整为 `F / G / H`，并同步更新了状态栏与 HUD 提示文案。
- 为普通小怪加入随机出场位置与刷新时间抖动，默认从竞技场四边随机位置刷出，不再沿固定边与固定节奏循环生成。
- 为 Boss 加入随机出场时间和随机边缘出生点，并把重开局时的随机种子改为运行时生成，避免每次重新开始都重复同一套出场节奏。
- 为模型测试补充“关闭随机项”的测试配置，保证实机默认随机化的同时，回归测试仍保持可重复、可稳定通过。

#### 验证

- 已执行 `cmake --build build-direct-run --config Debug --target survival_model_tests survival_view_demo`。
- 已执行 `build-direct-run\code\survival_model_tests.exe`，结果为 `Passed 20 model tests.`。
- 已执行 `build-direct-run\code\survival_view_demo.exe --smoke`。
- 已执行 Debug 版 `survival_view_demo.exe` 实际启动，确认当前构建产物可正常拉起窗口。

#### 已知限制

- 当前“小怪与 Boss 随机出场”仍然是伪随机 arena 边缘刷出，尚未加入与玩家距离下限、视野外优先、波次密度分层等更细的出生点约束，极端情况下仍可能刷在较靠近玩家的位置。
- `P1` 在前期恢复升级后，双人强度曲线较此前版本会明显上升；如果后续发现前期清怪过快，可能还需要继续回调 `P1` 自动开火频率、经验收益或终局前伤害成长。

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
