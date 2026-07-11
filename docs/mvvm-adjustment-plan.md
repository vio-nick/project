# MVVM 框架调整方案

本文用于分析当前项目在 MVVM 分层上的主要问题，并给出一套贴合现有代码、可分阶段落地的调整方案。目标不是推翻当前实现，而是在保留现有 `Model` 游戏规则与 `Snapshot` 数据结构价值的前提下，把职责边界重新拉正。

## 1. 目标

本项目后续应严格满足以下 MVVM 约束：

- `Model` 只负责游戏规则、状态推进和快照生成，不依赖 `QWidget`、`QMainWindow`、`QMouseEvent`、`QKeyEvent` 等界面类型。
- `ViewModel` 负责把 `Model` 状态转换成可绑定属性和可执行命令，并通过通知机制驱动界面刷新。
- `View` 只负责输入映射、控件显示和绘制，不直接持有或操作 `Model`。
- `app` 只负责对象创建、依赖注入、绑定关系建立和生命周期管理，不承载游戏规则。
- 输入进入系统的路径应为：
  `View 事件 -> View 层输入映射 -> ViewModel 命令 -> Model`
- 状态返回界面的路径应为：
  `Model -> ViewModel 属性/快照 -> View 绑定刷新`

## 2. 当前代码中的主要问题

### 2.1 `app` 层没有承担组合根职责

当前 `GameApp` 只是创建 `QApplication` 和 `MainWindow`，没有负责装配 `Model / ViewModel / View`：

- `code/app/GameApp.cpp`
- `code/app/GameApp.h`

真正的对象创建和绑定发生在 `MainWindow` 中：

- `MainWindow` 内部直接创建 `GameViewModel`
- `MainWindow` 内部直接创建 `GameWidget`
- `MainWindow` 内部直接创建并驱动 `QTimer`

这会导致：

- `app` 失去“组合根”作用
- `View` 反过来决定 `ViewModel` 生命周期
- 后续无法方便地替换 `ViewModel`、添加测试桩、或在不同窗口/模式下复用同一套 `ViewModel`

### 2.2 `View` 直接依赖具体 `GameViewModel`，且依赖面过宽

当前 `GameWidget` 直接持有 `GameViewModel*`，同时从中读取状态并调用命令：

- 读取：`snapshot()`、`logicalArenaSize()`
- 命令：`setAimTarget()`、`setFiring()`
- 通知：`snapshotChanged`

对应文件：

- `code/view/GameWidget.h`
- `code/view/GameWidget.cpp`

这会导致 `GameWidget` 同时承担：

- 读取完整场景状态
- 监听通知
- 发送用户命令
- 绘制细节

结果是 View 和 ViewModel 粘连过紧，`GameWidget` 无法被视为一个只依赖“只读状态 + 命令接口”的纯 View。

### 2.3 `MainWindow` 直接调用具体命令方法，缺少“指令绑定”

当前键盘输入在 `MainWindow` 中被硬编码为直接调用 `GameViewModel` 方法：

- `setMovementPressed`
- `setBossSkillPressed`
- `togglePause`
- `restart`

对应文件：

- `code/view/MainWindow.cpp`

这不是严格意义上的“命令绑定”，而是窗口类直接知道：

- 玩家编号
- 技能编号
- 具体命令方法名
- 按键与业务动作的映射细节

这会导致：

- 输入映射与业务命令耦合
- 以后更换按键方案、支持自定义按键、支持手柄或重放输入时，改动集中在 View 层具体窗口实现里

### 2.4 当前只有粗粒度通知，缺少属性绑定

目前唯一明确的通知信号是：

- `GameViewModel::snapshotChanged()`

对应文件：

- `code/viewmodel/GameViewModel.h`
- `code/viewmodel/GameViewModel.cpp`

当前通知机制的问题不是“完全没有通知”，而是通知粒度过粗：

- 状态栏文字没有绑定，仍然在 `MainWindow` 构造里写死
- 窗口标题没有绑定
- 暂停/胜利/失败等界面状态没有独立绑定属性
- `GameWidget` 只是在收到 `snapshotChanged` 后整块重绘

也就是说，目前只有“整帧重绘通知”，没有“属性绑定”：

- 没有 `Q_PROPERTY`
- 没有 `NOTIFY` 信号对应的只读属性
- 没有面向 Widgets 的状态同步接口

### 2.5 `GameViewModel` 既负责会话状态，又负责输入缓存，又负责默认配置

当前 `GameViewModel` 里同时负责：

- 持有 `GameModel`
- 持有输入缓存 `inputStates_`
- 管理暂停状态
- 推进 `tick`
- 生成快照
- 生成默认 `GameConfig`

对应文件：

- `code/viewmodel/GameViewModel.cpp`

这会让 `GameViewModel` 逐渐演化成一个“上帝对象”，后续继续增加：

- HUD 文本
- 升级面板
- 菜单状态
- 输入重绑定
- 过场演出

时会越来越难维护。

### 2.6 计时驱动放在 `MainWindow`，导致界面拥有游戏循环

当前定时器放在 `MainWindow`：

- `QTimer timer_`
- `timeout -> viewModel_.tick(0.016F)`

对应文件：

- `code/view/MainWindow.h`
- `code/view/MainWindow.cpp`

这意味着：

- 游戏循环由窗口决定
- 窗口销毁会直接终止逻辑循环
- 后续若需要 headless smoke、录像回放、暂停单步、固定步长测试，会被界面层牵制

### 2.7 `View` 与领域枚举、领域快照的使用边界还不够清晰

当前 `GameWidget` 直接依赖 `GameSnapshot`、`PlayerSnapshot`、`EnemySnapshot` 等共享快照结构。这本身不一定是错误，因为“只读绘制快照”本来就是 View 可见数据的一种合理形式。

真正的问题是：

- 当前 `GameWidget` 通过“完整 `GameViewModel` 指针”拿到这些快照，而不是通过“明确的只读场景状态接口”
- 状态读取和命令调用耦合在同一个对象上

因此问题不在 `Snapshot` 本身，而在“接口粒度不清”。

## 3. 当前依赖关系概览

当前结构更接近下面这种关系：

```text
GameApp
  -> MainWindow
       -> GameViewModel
            -> GameModel
       -> GameWidget
            -> GameViewModel
       -> QTimer
            -> GameViewModel::tick()
```

其中 `MainWindow` 和 `GameWidget` 都直接依赖具体 `GameViewModel`，而 `GameViewModel` 内部又直接决定了默认配置与模型实例。

## 4. 目标结构

建议调整为下面这种严格 MVVM 结构：

```text
GameApp / AppContext
  -> GameModel
  -> GameSessionViewModel
  -> GameSceneViewModel
  -> GameHudViewModel
  -> GameLoop
  -> MainWindow
       -> GameWidget
       -> Hud widgets / status bar
```

推荐依赖方向：

```text
View -> 只读 ViewModel + 命令接口
ViewModel -> Model
App -> Model + ViewModel + View
Model -> common
ViewModel -> common
View -> common / Qt
```

需要重点避免的依赖：

- `View -> Model`
- `View -> 具体业务规则`
- `ViewModel -> QWidget / QMainWindow / QMouseEvent / QKeyEvent`
- `Model -> Qt 窗口类`

## 5. 推荐拆分方案

### 5.1 `app/`：把组合根职责拿回来

建议新增或调整：

- `GameApp`
  - 创建 `QApplication`
  - 创建 `GameConfig`
  - 创建 `GameModel`
  - 创建各类 `ViewModel`
  - 创建 `MainWindow`
  - 建立所有绑定
- `GameLoop` 或 `FrameClock`
  - 内部持有 `QTimer`
  - 只负责按固定步长发出 `frameAdvanced(deltaSeconds)`

这样：

- `MainWindow` 不再创建 `GameViewModel`
- `MainWindow` 不再持有 `QTimer`
- `GameViewModel` 不再创建默认配置作为隐式启动策略

### 5.2 `viewmodel/`：拆分为“会话协调 + 场景状态 + HUD 状态 + 命令入口”

推荐至少拆成三类：

#### `GameSessionViewModel`

职责：

- 接收用户命令
- 维护输入状态缓存
- 调用 `GameModel::tick`
- 在模型变化后刷新其他 ViewModel

建议命令接口：

- `setMovementPressed(PlayerId id, MovementAxis axis, bool pressed)`
- `setAimTarget(PlayerId id, Vec2 worldPosition)`
- `setFiring(PlayerId id, bool firing)`
- `setBossSkillPressed(PlayerId id, BossSkillId skill, bool pressed)`
- `togglePause()`
- `restart()`
- `advanceFrame(float deltaSeconds)`

说明：

- 当前 `GameViewModel` 里的输入缓存逻辑大多可以保留，但应转移到“会话协调者”角色，而不是继续作为整个界面唯一入口对象。

#### `GameSceneViewModel`

职责：

- 暴露只读场景快照
- 暴露逻辑场地尺寸
- 提供场景变化通知

建议接口：

- `const GameSnapshot& scene() const`
- `QSizeF arenaSize() const`
- `sceneChanged()`
- `arenaSizeChanged()`

如果使用 Qt 6 的 Widgets 绑定能力，建议进一步用：

- `Q_PROPERTY(QSizeF arenaSize READ arenaSize NOTIFY arenaSizeChanged)`
- `Q_PROPERTY(bool paused READ paused NOTIFY pausedChanged)`

说明：

- `GameWidget` 后续只依赖 `GameSceneViewModel`
- `GameWidget` 不应再同时知道暂停、重开、技能触发等命令细节

#### `GameHudViewModel`

职责：

- 为主窗口和 HUD 提供可绑定属性

建议暴露的只读属性：

- `windowTitle`
- `statusMessage`
- `phaseText`
- `elapsedText`
- `enemyCountText`
- `canPause`
- `canRestart`
- `showFinaleHint`

建议使用：

- `Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)`
- `Q_PROPERTY(QString windowTitle READ windowTitle NOTIFY windowTitleChanged)`

说明：

- 当前写死在 `MainWindow` 构造函数里的标题和状态栏文本，应迁移到 `GameHudViewModel`
- `MainWindow` 不再自己拼业务文案

### 5.3 `view/`：把“输入映射”和“状态读取”拆开

#### `MainWindow`

`MainWindow` 应只负责：

- 创建并摆放控件
- 接收键盘事件
- 将键盘事件转换为“界面动作”
- 把动作绑定到 ViewModel 命令
- 监听 `HudViewModel` 属性更新窗口标题、状态栏、菜单可用性

`MainWindow` 不应再负责：

- 创建 `GameViewModel`
- 持有 `QTimer`
- 拼装业务状态文案
- 决定 `Model` 生命周期

#### `GameWidget`

`GameWidget` 应只负责：

- 接收鼠标输入
- 维护坐标映射
- 使用 `SceneViewModel` 提供的只读快照绘制
- 发出“瞄准变化”“射击按下/释放”这类 View 事件，或调用一个窄命令接口

推荐的两种实现方式：

1. 保守方案
   - `GameWidget` 只依赖 `GameSceneViewModel*`
   - 鼠标事件通过 Qt signal 发给 `MainWindow` 或 `GameSessionViewModel`
2. 更严格方案
   - `GameWidget` 依赖：
     - `GameSceneViewModel*`
     - `GameCommandSink*`
   - 读取状态和发送命令走两个独立接口

推荐优先采用第 1 种，改动更小。

## 6. 属性绑定方案

由于当前项目使用的是 Qt Widgets，而不是 QML，属性绑定不一定非要使用 QML 式 declarative binding，但至少应满足“View 不手写业务状态”的目标。

推荐做法：

### 6.1 在 ViewModel 中定义明确属性

例如：

```cpp
Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
Q_PROPERTY(QString windowTitle READ windowTitle NOTIFY windowTitleChanged)
Q_PROPERTY(QSizeF arenaSize READ arenaSize NOTIFY arenaSizeChanged)
```

### 6.2 在 `app` 或 `MainWindow::bindViewModels()` 中集中绑定

例如：

- `windowTitleChanged -> MainWindow::setWindowTitle`
- `statusMessageChanged -> QStatusBar::showMessage`
- `sceneChanged -> GameWidget::update`

关键点：

- 绑定逻辑要集中
- 文案生成留在 `ViewModel`
- Widget 只消费结果

### 6.3 场景绘制使用“只读快照缓存”

推荐不要在 `paintEvent()` 内反复从“完整 ViewModel”查询所有状态，而是：

- `GameSceneViewModel` 内维护最新快照
- `GameWidget` 在收到 `sceneChanged` 后更新本地只读引用或缓存并调用 `update()`

这会让绘制依赖更加清晰：

- `GameWidget` 依赖的是“场景状态”
- 而不是“整个会话控制器”

## 7. 指令绑定方案

当前项目最缺的是“命令层”的显式设计。建议把输入映射为稳定的业务命令，而不是由窗口类直接调用具体方法。

### 7.1 先定义动作语义，再绑定按键

建议新增动作枚举，例如：

```text
MoveP1Up
MoveP1Down
MoveP1Left
MoveP1Right
MoveP2Up
MoveP2Down
MoveP2Left
MoveP2Right
BossSkillPrimary
BossSkillSecondary
BossSkillTertiary
PauseToggle
Restart
PrimaryFire
AimTargetChanged
```

### 7.2 `View` 负责“按键 -> 动作”

例如：

- `W` 映射到 `MoveP1Up`
- 鼠标移动映射到 `AimTargetChanged`
- 左键按下/释放映射到 `PrimaryFire`

### 7.3 `ViewModel` 负责“动作 -> Model 命令”

例如：

- `MoveP1Up` 最终转换为 `PlayerInput`
- `PauseToggle` 最终转换为 `paused_` 切换
- `AimTargetChanged` 最终转换为 `PlayerId::two` 的瞄准方向

这样做的好处：

- 改按键时不改业务逻辑
- 支持键鼠、手柄、脚本输入时只扩展输入映射层
- 测试时可以直接测“命令接口”，不依赖真实窗口事件

## 8. 推荐落地步骤

为避免一次性大改，建议按以下顺序重构。

### 第 1 步：把组合根和游戏循环从 `View` 挪回 `app`

先做这些低风险调整：

- `GameApp` 创建 `GameModel`
- `GameApp` 创建 `GameSessionViewModel`
- `GameApp` 创建 `MainWindow`
- `GameApp` 或 `GameLoop` 持有 `QTimer`
- `MainWindow` 改为接收注入的 ViewModel，而不是自己 new

这一步完成后，至少要满足：

- `MainWindow` 不再拥有 `GameViewModel`
- `MainWindow` 不再拥有游戏循环

### 第 2 步：拆出 `SceneViewModel` 和 `HudViewModel`

在保持 `GameModel` 基本不动的情况下：

- 把 `snapshot()`、`logicalArenaSize()` 迁移到 `GameSceneViewModel`
- 把标题、状态栏、阶段文字、提示文案迁移到 `GameHudViewModel`

这一步完成后，至少要满足：

- `GameWidget` 不再依赖完整 `GameViewModel`
- `MainWindow` 的状态栏不再写死业务文案

### 第 3 步：把输入变成命令绑定

新增输入动作层：

- `MainWindow` 只做按键和鼠标事件映射
- `GameSessionViewModel` 提供稳定命令槽

这一步完成后，至少要满足：

- `MainWindow` 不直接写业务细节，如技能编号、角色逻辑判断
- 输入绑定可以被单独替换或测试

### 第 4 步：细化属性通知

在 `HudViewModel` 和 `SceneViewModel` 中补上：

- 只读属性
- 独立 `NOTIFY` 信号

这一步完成后，至少要满足：

- `snapshotChanged` 不再是唯一通知
- 标题、状态栏、暂停状态、结算提示等都能单独绑定

### 第 5 步：补充针对 ViewModel 的绑定测试

当前已有 `ViewModelTests.cpp`，后续应增加：

- HUD 属性变化测试
- 命令绑定后状态变化测试
- 暂停/重开命令的属性通知测试
- 场景快照刷新测试

## 9. 建议的目录内最终职责

推荐最终职责如下：

### `app/`

- `GameApp`
- `GameLoop`
- `GameCompositionRoot` 或等价装配类

### `viewmodel/`

- `GameSessionViewModel`
- `GameSceneViewModel`
- `GameHudViewModel`
- 如有必要，再拆 `GameInputViewModel`

### `view/`

- `MainWindow`
- `GameWidget`
- 可选：`InputMapper`
- 可选：`HudPanel`

### `common/`

- `GameSnapshot`
- `Types`
- 可选：输入动作枚举、只读状态 DTO

### `model/`

- 维持当前 `GameModel` 为核心规则主体
- 后续只在业务复杂度需要时继续拆子系统

## 10. 本轮重构完成后的验收标准

当按照本文完成第一轮 MVVM 校正后，应至少达到以下结果：

- `GameApp` 成为真正的组合根。
- `MainWindow` 不再创建 `GameViewModel`，也不再驱动游戏时钟。
- `GameWidget` 只依赖“只读场景状态”，不再依赖完整会话控制器。
- 主窗口标题、状态栏和阶段提示来自 `ViewModel` 属性绑定，而不是写死在 `View` 里。
- 输入从“直接调用具体方法”改为“动作/命令绑定”。
- `GameModel` 保持不依赖 Qt 窗口类。
- `ViewModel` 保持不依赖 `QWidget`、`QMainWindow`、`QMouseEvent`、`QKeyEvent`。

## 11. 总结

当前项目并不是“完全没有 MVVM”，而是停留在：

- 已有 `Model`
- 已有 `ViewModel`
- 已有通知信号

但还没有真正形成：

- 明确的组合根
- 面向 Widgets 的属性绑定
- 独立的命令绑定
- 窄接口解耦的 View 与 ViewModel 关系

因此本轮最重要的方向不是重写 `Model`，而是：

1. 收回 `app` 的装配职责
2. 拆小 `GameViewModel`
3. 补齐属性绑定
4. 补齐命令绑定
5. 缩小 `View` 对 `ViewModel` 的依赖面

按这个顺序推进，能在不推翻现有游戏逻辑的前提下，把当前实现逐步校正到更严格的 MVVM 结构。
