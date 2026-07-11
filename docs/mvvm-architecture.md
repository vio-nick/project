# MVVM 架构参考

本文用于指导后续 `code/` 下的实际实现，重点说明本项目采用 MVVM 时各层职责、依赖方向、绑定方式，以及 `app/` 层如何进一步减少耦合。课程依据主要来自 `Slides/SJDXQcourseware-src/lesson2/slide/topics/framework.tex`，并对照了 `lesson2/program/ex5`、`lesson2/program/ex6` 中的 Book、Meitu、Plane 示例。

## 1. 课程框架要点

第二讲的主线是：GUI 程序如果把数据、业务处理、输入响应、绘制全部放进窗口类，窗口和控件文件会快速膨胀，团队协作也会互相阻塞。因此需要把界面无关的数据和规则拆出来。

课程从 MVC 过渡到 MVP，再落到 MVVM：

- MVC 把数据和处理放进 Model，View 负责窗口、控件、绘制和输入；问题是 View 仍然直接持有 Model，耦合较强。
- MVP 在中间加入 Presenter，用接口把 View 和 Model 隔开；问题是接口和 Presenter 容易膨胀。
- MVVM 保留中间层，但把 View 和 ViewModel 之间的交互收束成三类绑定：属性绑定、命令绑定、事件通知绑定。

课程示例中，App 层负责创建各层对象并完成绑定。例如 Plane 示例的 `AirApp` 绑定地图属性、图片属性、命令和通知；Book 示例中 `BookApp` 创建 `InfoModel`、`BookViewModel`、`MainWindow`，再把属性、命令和通知接起来。这个思路适合本项目继续使用。

需要注意：课程 Plane 示例在 ex5/ex6 中为了简化，把游戏地图直接放在 `GameViewModel`，相当于轻量 MVFM。我们的生存射击游戏包含碰撞、刷怪、伤害、升级、Boss、PvP 等规则，不能把规则都放进 ViewModel，因此应保留独立 Model 层。

## 2. 总体依赖方向

推荐目录仍按项目约定保持轻量：

```text
code/
  app/
  common/
  model/
  viewmodel/
  view/
  assets/
  tests/
```

依赖方向应尽量保持单向：

```text
app
 ├── view
 ├── viewmodel
 └── model

view ────────> common
viewmodel ───> model ───> common
viewmodel ───> common
tests ───────> model / viewmodel / common
```

约束如下：

- `model/` 只依赖 `common/` 和 C++ 标准库，不依赖 Qt 窗口、控件、绘图、资源类。
- `viewmodel/` 可以聚合并调用 `model/`，但不依赖 `view/`。
- `view/` 不依赖 `model/`，也不直接修改 Model；View 只接收 App 绑定给它的只读属性、命令和通知入口。
- `app/` 可以看见所有层，但只做对象创建、生命周期管理和绑定，不承接游戏规则。
- `common/` 只放跨层共享的轻量契约，不放具体业务系统。

## 3. 三种绑定

### 属性绑定

属性绑定解决“View 读什么”的问题。ViewModel 将 Model 数据转换成 View 适合绘制或显示的只读数据，再暴露给 View。

本项目建议先使用快照结构，而不是让 View 直接读取 Model 内部容器：

```text
Model 世界状态
  -> ViewModel 生成 GameSnapshot / HudSnapshot / UpgradeSnapshot
  -> View 只读快照并绘制
```

快照可以放在 `common/`，例如：

- `GameSnapshot`：可绘制实体、投射物、掉落物、场景尺寸、当前阶段。
- `PlayerHudSnapshot`：玩家血量、等级、经验、武器或增益。
- `UpgradeOptionsSnapshot`：升级选择项。
- `MatchResultSnapshot`：胜利、失败、PvP 获胜者、结算信息。

快照应尽量是普通 C++ 类型，避免出现 `QWidget`、`QPainter`、`QPixmap` 等 View 专属对象。

这里要区分快照的“类型定义”和“内容构建”：

- 快照类型定义适合放在 `common/`，因为 View 和 ViewModel 都要包含它，测试也常常要读取它。
- 快照内容属于 ViewModel 对外暴露的属性，优先由 ViewModel 根据 Model 的只读状态组装。
- Model 可以在早期为了实现速度临时维护快照，但长期更清晰的方向是让 Model 保持领域状态，ViewModel 负责转换成快照。
- App 只创建和绑定对象，不负责填充快照字段；否则 App 会混入表现层逻辑，变成新的耦合点。

推荐实现方式：

```cpp
// common/GameSnapshot.h
struct GameSnapshot {
    std::vector<PlayerSnapshot> players;
    std::vector<EnemySnapshot> enemies;
    HudSnapshot hud;
};

// viewmodel/GameViewModel.h
class GameViewModel : public QObject {
    Q_OBJECT

public:
    const GameSnapshot& snapshot() const noexcept;

signals:
    void snapshotChanged();

private:
    void rebuildSnapshotFromModel();

    GameSession& model_;
    GameSnapshot snapshot_;
};
```

View 只读取 `GameViewModel::snapshot()` 返回的只读引用，不保存可修改指针，也不从 Model 重新查询实体。每次 Model 被推进或规则状态变化后，ViewModel 调用 `rebuildSnapshotFromModel()` 更新缓存，再发出通知。

如果某些数据更新频率不同，可以拆多个属性，而不是让一个巨大的快照承担所有显示：

- `gameSnapshot()`：场景实体、子弹、掉落物、特效。
- `hudSnapshot()`：血量、经验、时间、阶段。
- `upgradeSnapshot()`：升级选项。
- `resultSnapshot()`：结算结果。

拆分的标准是“刷新频率和界面区域不同”，不是“字段多了就拆”。第一阶段可以先用一个 `GameSnapshot`，等 HUD、升级面板、结算面板复杂后再分开。

### 命令绑定

命令绑定解决“View 如何表达用户动作”的问题。View 不应调用 Model 方法，而是把输入转换为 ViewModel 暴露的命令。

课程示例用过接口命令、`std::any`、`std::function` 和 Qt 信号槽。对本项目，第一阶段建议优先用类型明确的 `std::function` 或小型命令接口，避免过早引入复杂序列化式参数。

命令命名应面向游戏意图，而不是面向按键或按钮：

- `setPlayerMoveIntent(PlayerId, MoveIntent)`
- `setPlayerAimIntent(PlayerId, AimIntent)`
- `triggerPlayerAction(PlayerId, ActionIntent)`
- `pauseGame()`
- `resumeGame()`
- `restartGame()`
- `chooseUpgrade(PlayerId, UpgradeChoiceId)`
- `advanceFrame(Duration dt)` 或 `tick(milliseconds)`

View 层负责把 `WASD`、方向键、鼠标、按钮等转换成这些意图。移动、碰撞、伤害、刷怪、升级是否成功，由 ViewModel 调用 Model 决定。

推荐实现方式有两种，项目中选一种为主即可。

第一种是 Qt 项目里最直接的 ViewModel 方法命令。View 持有或被注入 `GameViewModel`，输入事件只调用 ViewModel 的公开命令方法：

```cpp
// viewmodel/GameViewModel.h
class GameViewModel : public QObject {
public:
    void setPlayerMoveIntent(PlayerId id, MoveIntent intent, bool pressed);
    void setPlayerAimTarget(PlayerId id, Vec2 worldPosition);
    void setPlayerFiring(PlayerId id, bool firing);
    void pauseGame();
    void restartGame();
    void advanceFrame(float deltaSeconds);
};

// view/MainWindow.cpp
void MainWindow::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_W) {
        viewModel_->setPlayerMoveIntent(PlayerId::one, MoveIntent::up, true);
    }
}
```

这种方式代码少，适合当前课程项目。它的约束是：View 只能调用 ViewModel 的命令方法，不能调用 Model，也不要在 View 里判断移动是否合法、伤害是否成立。

第二种是更显式的命令对象或 `std::function` 绑定。App 把命令函数注入 View，View 不需要知道具体 ViewModel 类型：

```cpp
// common/Commands.h
using MoveCommand = std::function<void(PlayerId, MoveIntent, bool)>;
using PauseCommand = std::function<void()>;

// view/GameCanvas.h
class GameCanvas : public QWidget {
public:
    void setMoveCommand(MoveCommand command);
    void setPauseCommand(PauseCommand command);

private:
    MoveCommand moveCommand_;
    PauseCommand pauseCommand_;
};

// app/GamePart.cpp
canvas.setMoveCommand([&viewModel](PlayerId id, MoveIntent intent, bool pressed) {
    viewModel.setPlayerMoveIntent(id, intent, pressed);
});
```

这种方式解耦更强，适合后续拆 `MainWindow`、`GameCanvas`、`HudWidget`、`UpgradeOverlay`，也方便用 mock command 做界面烟测。代价是样板代码更多。若优先保证进度，可先用 ViewModel 方法命令；若优先完成清晰解耦，可在 App 层使用 `std::function` 命令绑定。

### 事件通知绑定

事件通知解决“View 什么时候刷新”的问题。Model 改变后通知 ViewModel；ViewModel 更新快照后通知 View。

课程示例使用属性 ID，例如 `PROP_ID_MAP`，避免字符串比较和散乱常量。本项目也可以在 `common/` 中定义属性 ID：

- `GameSnapshotChanged`
- `HudChanged`
- `UpgradeOptionsChanged`
- `PhaseChanged`
- `ResultChanged`
- `AssetsChanged`

Qt 实现时有两种可选路线：

- 轻量 C++ 路线：在 `common/` 中实现类似课程 `PropertyTrigger` 的观察者工具，ViewModel 发出属性 ID，View 注册回调。
- Qt 路线：ViewModel 可以继承 `QObject` 并发信号，但不要把 `QWidget`、绘制逻辑或 View 指针放进 ViewModel。

无论用哪种路线，通知只传“哪个属性变了”或少量必要上下文；大量绘制数据仍通过只读快照读取。

Qt Widgets 下推荐先采用 Qt 信号槽作为通知绑定：

```cpp
// viewmodel/GameViewModel.h
signals:
    void snapshotChanged();
    void hudChanged();
    void phaseChanged(GamePhase phase);

// app/GamePart.cpp
QObject::connect(&viewModel, &GameViewModel::snapshotChanged, &canvas, qOverload<>(&GameCanvas::update));
QObject::connect(&viewModel, &GameViewModel::hudChanged, &hudWidget, &HudWidget::refreshFromSnapshot);
```

通知发出位置应在 ViewModel 中，而不是 View 中。典型顺序是：

```text
View 调用命令
  -> ViewModel 调用 Model
  -> ViewModel 重新生成快照
  -> ViewModel emit snapshotChanged()
  -> View 收到通知后读取 snapshot 并刷新
```

如果不想让 ViewModel 继承 `QObject`，也可以照课程示例在 `common/` 中实现轻量观察者：

```cpp
enum class PropertyId {
    gameSnapshot,
    hud,
    upgradeOptions,
    result,
};

using PropertyNotification = std::function<void(PropertyId)>;
```

两种方式不要混着大规模使用。Qt GUI 主线建议用信号槽；纯 Model 测试和非 Qt 核心逻辑不依赖信号槽。通知里不要直接携带完整 `GameSnapshot`，避免不必要复制，也避免 View 误以为通知数据就是权威状态；权威的可绘制状态仍通过 ViewModel 的只读属性读取。

## 4. 各层职责

### common/

`common/` 是共享契约层，目标是让 Model、ViewModel、View、App 可以独立编译和协作。

适合放入：

- 基础类型：`Vec2`、`Rect`、`Size`、`EntityId`、`PlayerId`。
- 枚举：`GamePhase`、`EntityKind`、`TeamId`、`DamageKind`、`MoveIntent`、`ActionIntent`。
- 快照：`GameSnapshot`、`EntitySnapshot`、`ProjectileSnapshot`、`HudSnapshot`。
- 命令接口或命令别名：例如 `using MoveCommand = std::function<void(PlayerId, MoveIntent)>;`。
- 属性 ID 和通知工具。

不适合放入：

- 敌人 AI、碰撞、伤害、升级等具体规则。
- Qt 窗口、画布、图片对象。
- 为了方便而共享的全局变量。

### model/

`model/` 是核心游戏规则层，负责“游戏真实发生了什么”。

建议第一阶段包含：

- `GameSession` 或 `GameWorld`：一局游戏的状态入口。
- `Player`、`Enemy`、`Projectile`、`Pickup` 等实体数据。
- `Arena`：场景边界、出生点、障碍或可用区域。
- `InputState`：由 ViewModel 传入的玩家意图状态。
- `CombatSystem`：攻击、伤害、冷却、无敌帧。
- `CollisionSystem`：玩家、敌人、子弹、掉落物、边界碰撞。
- `EnemySpawner` / `DifficultyCurve`：按时间刷怪和提升难度。
- `UpgradeSystem`：经验、升级选项、增益应用。
- `PhaseController`：开始、战斗、升级、Boss、PvP、胜利、失败、暂停的状态切换。

Model 对外提供明确方法，例如：

- `startNewRun(config)`
- `setPlayerIntent(playerId, intent)`
- `tick(dt)`
- `chooseUpgrade(playerId, choiceId)`
- `pause()` / `resume()`
- `reset()`
- `snapshotSource()` 或只读 getter，供 ViewModel 生成快照。

Model 不应该知道 ViewModel 和 View 是否存在。需要通知时，只通知属性变化或状态变化，不调用界面函数。

### viewmodel/

`viewmodel/` 是 View 与 Model 的中介，负责“把规则状态组织成界面可用的数据和命令”。

核心类建议：

- `GameViewModel`：聚合 `GameSession`，暴露主游戏快照、HUD 快照、阶段状态和命令。
- `PlayerViewModel`：当双人 HUD、输入或状态复杂后再拆分。
- `UpgradeViewModel`：当升级界面开始复杂后再拆分。
- `ResultViewModel`：当胜负结算或 PvP 结果复杂后再拆分。

ViewModel 负责：

- 接收 View 命令，调用 Model。
- 在每帧 tick 后，从 Model 生成或更新快照。
- 接收 Model 通知，转换数据，触发自己的通知。
- 将模型内部状态转换为适合绘制的枚举、数值、文本或快照。

ViewModel 不负责：

- 具体键盘按键映射。
- 用 `QPainter` 绘制实体。
- 加载窗口控件和布局。
- 决定碰撞、伤害、刷怪、升级是否成立。

如果某个 ViewModel 变得很大，优先按数据职责拆分，而不是按按钮或菜单拆分。比如拆成 `ArenaViewModel`、`HudViewModel`、`UpgradeViewModel`，不要拆成 `StartButtonViewModel`、`PauseButtonViewModel`。

### view/

`view/` 是 Qt 界面层，负责“用户看到什么、输入从哪里来”。

建议包含：

- `MainWindow`：主窗口、菜单、暂停/重开入口、状态栏或布局容器。
- `GameCanvas`：游戏绘制区域，读取 `GameSnapshot` 绘制场景、玩家、敌人、子弹、掉落物、Boss。
- `HudWidget`：显示玩家血量、等级、经验、时间、阶段。
- `UpgradeOverlay`：升级选择。
- `ResultOverlay`：胜利、失败、PvP 结果。

View 负责：

- Qt 控件创建、布局、输入事件、计时器、绘制。
- 把键盘/鼠标/按钮转换为 ViewModel 命令。
- 根据 ViewModel 通知刷新对应区域。
- 管理图片、字体、音效等显示资源；资源路径不要写死为个人机器路径。

View 不负责：

- 计算敌人移动和碰撞结果。
- 改写玩家生命、敌人生命、经验值。
- 直接包含或调用 Model。

### app/

`app/` 是装配层，负责“这些对象怎么被创建并接到一起”。

建议包含：

- `GameApp`：程序级入口，创建 `QApplication` 所需对象之外的游戏对象，启动主窗口。
- `GamePart`：一套 `Model + ViewModel + View` 对象组合；当未来有开始界面、设置对话框、游戏局、结算窗口等多个组合时使用。
- `AppCommands`：只有当命令需要创建或销毁整套对象时，才把命令实现放在 App 层。

App 负责：

- 创建 Model、ViewModel、View。
- 设定对象生命周期和析构顺序。
- 将 Model 注入 ViewModel，或创建包含 Model 的 ViewModel。
- 将 ViewModel 注入 View，或把 ViewModel 的属性、命令、通知绑定给 View。
- 绑定 ViewModel 属性到 View。
- 绑定 View 命令入口到 ViewModel。
- 绑定 ViewModel 通知到 View 刷新函数。
- 需要时创建新的 Part，例如重新开始一局、打开设置窗口。

App 不负责：

- 敌人 AI、碰撞、伤害、升级等游戏规则。
- 绘制具体实体。
- 作为 Model 和 View 之间的事件转发器。
- 生成 `GameSnapshot`、`HudSnapshot` 或升级选项等 ViewModel 输出属性。

课程中特别提到：当一个命令的执行体需要创建新的 View/ViewModel/Model 对象时，命令如果仍放在 ViewModel 中会重新产生耦合。这类命令可以由 App 或 Part 实现。

推荐的 App 装配边界如下：

```text
GameApp / GamePart
  创建 GameModel
  创建 GameViewModel，并传入 GameModel
  创建 MainWindow / GameCanvas
  将 ViewModel 暴露的 snapshot 绑定给 View
  将 View 的输入命令绑定到 ViewModel
  将 ViewModel 的 snapshotChanged 绑定到 View 的刷新函数
```

不推荐的做法：

```text
GameApp
  读取 Model 内部实体
  生成 GameSnapshot
  再交给 View 绘制
```

后一种会让 App 同时知道 Model 内部结构和 View 展示需求，短期看起来集中，长期会让功能扩展、测试和替换界面都变难。

## 5. 本项目推荐交互流程

一次普通游戏帧建议这样流动：

```text
View 接收输入
  -> 转换成 PlayerId + MoveIntent / ActionIntent
  -> 调用 ViewModel 命令
  -> ViewModel 更新 Model 的输入状态

View 的定时器或 App 的主循环触发 tick
  -> 调用 ViewModel.advanceFrame(dt)
  -> ViewModel 调用 Model.tick(dt)
  -> Model 更新移动、刷怪、碰撞、伤害、升级、阶段
  -> ViewModel 生成 GameSnapshot / HudSnapshot
  -> ViewModel 发出 SnapshotChanged / HudChanged
  -> View 重绘画布和 HUD
```

升级选择流程：

```text
Model 判断玩家升级
  -> ViewModel 生成 UpgradeOptionsSnapshot
  -> ViewModel 发出 UpgradeOptionsChanged
  -> View 显示升级层
  -> 玩家选择
  -> View 调用 chooseUpgrade 命令
  -> ViewModel 调用 Model.chooseUpgrade
  -> Model 应用增益并回到战斗阶段
```

Boss 后 PvP 流程：

```text
Model 进入 PvP 阶段
  -> ViewModel 更新 Phase / Hud / Snapshot
  -> View 显示 PvP 状态
  -> View 继续发送两名玩家输入意图
  -> Model 启用玩家间伤害和胜负判定
  -> ViewModel 发出 ResultChanged
```

## 6. 第一阶段最小闭环

为了快速跑通架构，第一版不要一次性实现所有系统。建议最小闭环如下：

1. `common/` 先冻结 `Vec2`、`PlayerId`、`MoveIntent`、`GamePhase`、`EntitySnapshot`、`GameSnapshot`、属性 ID、命令别名。
2. `model/` 实现一个 `GameSession`：场景尺寸、一个玩家、一个敌人或假敌人、边界限制、`tick(dt)`，并提供只读状态访问。
3. `viewmodel/` 实现 `GameViewModel`：持有或引用 `GameSession`，提供移动命令、tick 命令、只读 `GameSnapshot`、通知，并负责把 Model 状态转换为快照。
4. `view/` 实现 `MainWindow` + `GameCanvas`：定时器、键盘映射、读取快照绘制占位图形。
5. `app/` 实现 `GameApp` / `GamePart`：创建 Model、ViewModel、View，注入依赖，绑定属性、命令、通知，显示窗口。
6. `tests/` 或最小烟测验证 Model：玩家移动不越界、tick 后快照变化、暂停后 tick 不推进。

这个闭环完成后，再逐步添加子弹、碰撞、刷怪、掉落、升级、Boss、双人和 PvP。

## 7. 常见边界问题

- 不要让 View 直接包含 `model/` 头文件。
- 不要把 `QPainter`、`QPixmap`、`QWidget` 放进 Model。
- 不要把敌人 AI、碰撞、伤害写在 `GameCanvas::paintEvent` 或键盘事件里。
- 不要把 `common/` 变成杂物目录；只有跨层共享契约才能进 common。
- 不要让 ViewModel 按界面按钮流水账组织逻辑；它应面向游戏状态和命令。
- 不要用全局变量连接各层。
- 如果 View 持有 ViewModel 暴露的只读指针或引用，App 必须保证 View 先于 ViewModel 和 Model 解除绑定或析构。
- 如果后续引入多线程，Model 更新和 View 绘制必须通过主线程安全地同步，不能让 View 在绘制时读取正在被后台线程修改的数据。

## 8. 对照课程示例的取舍

- 保留课程的 `app/common/model/viewmodel/view` 分层思想。
- 保留属性 ID + 通知机制，但 Qt 下可以用信号槽替代轻量观察者。
- 保留命令绑定思想，优先使用类型明确的命令，避免运行时才发现参数不匹配。
- 保留只读属性暴露思想，但本项目优先暴露快照，避免 View 直接窥探 Model 内部结构。
- 不照搬 Plane 示例中“取消 Model 层”的简化做法；本项目规则复杂，应让 Model 承担真实游戏逻辑。
- 可借鉴 MVFM 思想，把资源显示、HUD、升级面板等 ViewModel 拆小，但不要过早制造大量接口和目录。

## 9. 当前 `mvvm` 最小框架分支反馈

当前 `mvvm` 分支选择先重开一个最小 MVVM 框架，只保留 `P2` 移动和射击作为验证闭环。这个方向可以接受：当旧版本功能已经较多时，直接在完整玩法上重构容易把规则、输入、绘制和生命周期继续搅在一起；先建立最小骨架，再逐步接回功能，是更稳的做法。

因此评价当前分支时，不应把“缺少敌人、Boss、双人、成长”简单视为最终功能回退，而应把它看成一个架构基线。不过后续 PR 需要明确说明：当前分支验证的是 `app / model / viewmodel / view` 的依赖方向、绑定方式和生命周期，不是完整玩法实现。

### 9.1 已经改善的部分

- `GameApp` 开始承担组合根职责，集中创建 `GameModel`、`GameSessionViewModel`、`GameSceneViewModel`、`GameHudViewModel`、`GameLoop` 和 `MainWindow`。
- `GameLoop` 从 `MainWindow` 中拆出，游戏帧推进不再由窗口类直接拥有。
- 原来的单一 `GameViewModel` 被拆成会话、场景和 HUD 三个 ViewModel，后续可以按职责扩展。
- `GameWidget` 主要依赖 `GameSceneViewModel` 的场景属性，并通过 Qt 信号发出鼠标输入，不再直接依赖完整会话控制器。
- `MainWindow` 不再创建 ViewModel 或持有定时器，窗口层的生命周期职责减轻。
- Model 保持不依赖 Qt 窗口类，仍可通过普通 C++ 测试验证。

这些改动说明当前分支已经具备一个可继续扩展的 MVVM 骨架。

### 9.2 仍需守住的边界

当前分支虽然比旧结构清晰，但还没有完全达到最终目标。

**App 绑定职责还可以继续收口。**  
`GameApp` 已经创建主要对象，并绑定 `GameLoop::frameAdvanced -> GameSessionViewModel::advanceFrame`。但 `MainWindow` 内部仍绑定 `GameWidget` 输入信号到 `GameSessionViewModel` 命令，也绑定 HUD 属性到窗口标题和状态栏；`GameWidget` 构造函数里也直接绑定 `GameSceneViewModel` 的通知。更严格的方向是新增 `GamePart` 或 `GameCompositionRoot`，在 `GamePart::bind()` 中集中完成这些信号槽连接，View 只暴露信号、槽、setter 或窄接口。

**Snapshot 仍处于过渡状态。**  
当前 `GameModel` 仍持有并生成 `GameSnapshot`，`GameSessionViewModel` 再把 `model.snapshot()` 转给 Scene/HUD ViewModel。最小框架阶段这样做简单直接，可以接受；但长期更清晰的方向仍是：Model 保存领域状态，ViewModel 负责组装面向 View 的 `GameSnapshot / HudSnapshot`。如果短期不改，也要避免把所有展示字段继续堆进 Model 的 `syncSnapshot()`。

**命令接口仍偏 P2 专用。**  
当前命令如 `setMoveUpPressed()`、`setMoveDownPressed()`、`setAimTarget()`、`setFiring()` 适合 P2 最小演示，但接回双人和终局 Boss 前，应改成带玩家 ID 和语义动作的形式：

```cpp
void setPlayerMoveIntent(PlayerId id, MoveIntent intent, bool pressed);
void setPlayerAimTarget(PlayerId id, Vec2 worldPosition);
void setPlayerFiring(PlayerId id, bool firing);
void setBossSkillPressed(PlayerId id, BossSkillId skill, bool pressed);
```

这样 P1、P2、Boss 形态、测试输入和未来可能的回放输入都能复用同一套命令入口。

**View 仍直接依赖具体 ViewModel 类。**  
`GameWidget` 直接持有 `GameSceneViewModel*`，`MainWindow` 直接持有三个具体 ViewModel 指针。课程项目不一定需要立即抽出接口；但下一步至少应把绑定移动到 App/GamePart，避免 View 继续扩大对具体 ViewModel 的认知。

**快照拷贝链需要控制。**  
当前状态流大致是：

```text
Model snapshot_
  -> GameSessionViewModel 局部 scene
  -> GameSceneViewModel scene_
  -> GameWidget scene_
```

最小 demo 中没有性能问题，但恢复敌人、子弹、掉落、特效之后，频繁整帧拷贝会变重。后续可以让 `GameSceneViewModel` 保留一份权威场景快照，`GameWidget` 绘制时只读引用；或者拆分场景/HUD/升级/结果快照，减少无关区域刷新。

### 9.3 接回完整功能的建议顺序

建议不要把旧 `dev` 的完整 `GameModel` 一次性复制回来。更稳的顺序是：

1. 保持当前最小框架可构建、可测试、可运行。
2. 把命令接口改成带 `PlayerId` 的通用形式。
3. 接回 P1 输入，但仍只做移动/射击，不接 Boss。
4. 接回敌人和碰撞，优先恢复 Model 测试。
5. 接回 HUD 字段，例如生命、敌人数量、阶段、胜负。
6. 接回掉落、成长、Boss、终局状态。
7. 最后补资源、美术和复杂特效。

每一步都应保持：

```text
View 事件
  -> ViewModel 命令
  -> Model 规则
  -> ViewModel 属性 / Snapshot
  -> View 通知刷新
```

一旦某个功能需要 View 直接修改 Model，或者需要 App 生成业务数据，就说明边界开始偏了。

### 9.4 合并前建议

如果要把当前 `mvvm` 分支合入集成分支，PR 说明中建议明确：

- 这是一个最小 MVVM 框架基线。
- 当前故意不保留完整玩法，目的是避免在大体量功能上直接重构导致耦合反弹。
- 旧玩法不会丢弃设计目标，但需要按新框架分阶段接回。
- 后续功能 PR 必须说明改动落在哪一层，以及是否新增或恢复了 Model/ViewModel 测试。

这样团队对分支意图会更一致，也能避免把“最小框架”误解成“功能回退后的最终版本”。
