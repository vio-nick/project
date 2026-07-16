# MVVM 架构开发规范

本文约束 `code/` 的实现边界，适用于本项目的 Qt Widgets + C++ 游戏。规范以保留的课程摘要 [`SJ-26-notes.md`](SJ-26-notes.md) 中 SJ-26-2、SJ-26-3 及 lesson2 ex5/ex6 要点为依据；它定义的是本项目的严格 MVVM 验收标准，而不是对所有 MVVM 实现风格作排他性定义。

## 1. 核心模型

本项目采用四个协作层：

```text
View --属性/命令/通知绑定-- ViewModel --直接协作-- Model
  ^                                                   |
  +--------------------- 通知链 -----------------------+

App：创建对象、建立绑定、管理生命周期
```

- `Model` 保存领域数据并执行游戏规则。
- `ViewModel` 聚合一个或多个 `Model`，直接调用其方法，向 `View` 暴露可绘制属性和逻辑命令。
- `View` 负责 Qt 控件、绘制，以及把原始系统输入映射为数据或命令参数。
- `App` 是组合根：创建对象、建立三种绑定、管理对象与借用关系的生命周期。

严格 MVVM 的判断重点是依赖和交互方向，而不是每份显示数据必须经过复制或每个目录必须恰有一个类。

## 2. 三种绑定

`View` 与 `ViewModel` 只能通过以下三种绑定协作，不能直接调用某个 `ViewModel` 实例的方法。

### 2.1 属性绑定

属性绑定回答“View 要读什么”。`ViewModel` 向 `View` 暴露只读、可绘制的数据；`View` 只读取它们来绘制或更新控件。

本项目使用稳定的只读属性指针提供绘制数据，`App` 在启动时将其注入 View；属性变化由 ViewModel 的具名 Qt signal 通知，`GameApp` 用 `QObject::connect` 将信号连接到 View 的局部刷新 slot。该机制不使用 `Q_PROPERTY`、`PropertyTrigger` 或属性 ID 分发器。

```text
Model 数据
  -> ViewModel 选择、组合或转换
  -> 可绘制属性 / 只读快照
  -> View 绘制
```

转换不是强制的：若 `Model` 数据类型已经恰好是可绘制数据，`ViewModel` 可以直接暴露或转发该只读数据，不应为了“经过 ViewModel”而无意义复制一份。例如游戏场景的坐标、半径、弹道等若同时是领域状态和绘制所需数据，可由 `Model` 维护 `GameSnapshot`，再由 `ViewModel` 对外暴露。

若需要格式化文本、筛选实体、组合多个模型数据、选择图像帧或将领域数据转为显示数据，则转换属于 `ViewModel`。`GameHudViewModel` 把 HUD 数值变为状态栏文本就是这一类。

### 2.2 命令绑定

命令绑定回答“View 如何表达意图”。`View` 只创建参数并调用已绑定命令，不知道实现命令的 `ViewModel` 具体类型。

- 原始键鼠事件先在 `View` 映射为 `PlayerInput`、方向、文件名等数据。
- `View` 保存的是命令接口、`std::function` 或 Qt signal/slot 入口，不保存 `ViewModel*` 后直接调用其业务方法。
- `ViewModel` 可以直接调用 `Model` 方法；这不是跨层违规，而是其聚合和协调职责。
- 对 C++ 代码，优先使用带签名的 `std::function`；Qt 代码可使用 signal/slot。课程中的通用 `ICommandBase` 也是可用的替代方案。
- 命令名应描述领域动作或数据处理，例如 `applyPlayerInput`、`restart`、`load`；不要把 `KeyLeftPressed`、`MouseMove` 这类界面事件术语下沉到 `ViewModel`。

### 2.3 通知绑定

通知绑定回答“何时刷新”。本项目对会影响已暴露属性的变化要求保留两段通知链：

```text
Model 状态/可绘制数据变化
  -> Model 通知 ViewModel
  -> ViewModel 更新或转发属性并通知 View
  -> View 刷新
```

`Model -> ViewModel` 可保留纯 C++ 观察者、回调或轻量事件；所有 Qt View/ViewModel 间的 UI 状态通知使用具名 Qt signal/slot。只有“待处理输入”改变、但尚未改变任何已暴露场景/HUD 数据时，不要求抢先发送刷新通知；实际 `tick()` 或规则执行后必须通知。

`App` 可以建立 `ViewModel -> View` 的连接，但不能成为业务通知的接收者、翻译者或规则执行者。

## 3. 分层职责与依赖

推荐目录：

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

允许的主要依赖如下：

```text
app -> view / viewmodel / model / common
view -> view binding contract / common
viewmodel -> model / common
model -> common
tests -> model / viewmodel / common
```

### 3.1 Model

`model/` 负责真实游戏状态和规则：推进帧、移动限制、碰撞、伤害、冷却、生成、阶段切换等。它不得依赖 Qt 窗口、控件、绘制或 `view/`、`viewmodel/`。

`Model` 可以维护领域快照；只要该快照不含 Qt 控件或 View 指针，并且是跨层稳定数据，它可以同时成为可绘制数据源。规则本身仍必须保留在 `Model`，不能因为数据可绘制就迁移到 `ViewModel`。

### 3.2 ViewModel

`viewmodel/` 负责模型协作、显示数据组织和逻辑命令：

- 聚合并调用 `Model`；
- 接收 `Model` 通知；
- 选择、转换或直接转发可绘制属性；
- 暴露命令，并通知 `View` 刷新。

它不得依赖 `view/`，不得创建控件、处理 `QKeyEvent`/`QMouseEvent`，也不得用 `QPainter` 绘制。它不应长期保存键位、鼠标按钮、原始鼠标坐标等界面事件状态。

一个游戏可按功能拆分多个 `ViewModel`。课件所说的 MVFM 是可选细分：偏数据的功能模型与偏界面的 `ViewModel` 可并列协作；本项目现阶段仍以 `GameModel` 作为规则模型，不必为了形式改名为 FM。

### 3.3 View

`view/` 负责 Qt 控件、布局、绘制、坐标换算和局部输入状态。它可以读取已绑定的只读属性，根据鼠标位置和场景属性计算瞄准方向，并把输入组织为 `PlayerInput`。

`view/` 不得包含 `model/` 或具体 `viewmodel/` 头文件，不得直接修改 `Model`，不得在 `paintEvent` 中实现游戏规则。它只能保存由 `App` 注入的属性指针、命令入口和刷新 slot。

### 3.4 App

`app/` 负责创建 `Model`、`ViewModel`、`View` 和游戏循环，并完成属性、命令、通知绑定。它不得拼装领域快照、承接游戏规则或在通知回调中编写显示转换。

当某个命令需要新建一整套 `View`、`ViewModel`、`Model` 对象时，命令实现者可以是 `App` 或专门的 `Part` 组合对象；普通游戏动作仍应由 `ViewModel` 协调 `Model` 完成。

## 4. common/ 的边界

`common/` 只放确实跨层使用、且具有稳定语义的轻量契约：

- 值类型和数学类型：`Vec2`；
- ID、枚举和跨层输入数据：`PlayerId`、`GamePhase`、`PlayerInput`；
- 只读快照：`GameSnapshot`、`HudSnapshot`；
- 跨层通用的轻量数据或通用命令基类（若项目确有多个层共同使用）。

不得放入只被一个模块使用的游戏规则、仅某个 ViewModel 使用的具体命令、Qt 视图对象，或为未来猜测而预建的类型。通用命令接口可以在 `common/`，具体命令及其专属参数应在所属 `ViewModel` 附近；带明确签名的 `std::function` 不需要额外抽象接口。

## 10. 当前 Qt signal/slot 绑定实现

为统一 Qt Widgets 代码中的绑定方式，当前项目将 **View/ ViewModel 间的命令与 UI 状态通知** 固定为 Qt signal/slot：

- `MainWindow` 声明 `playerInputRequested`、`pauseRequested` 和 `restartRequested` 信号；View 只负责把键鼠状态整理为 `PlayerInput` 后发出信号。
- `GameSessionViewModel` 将 `applyPlayerInput`、`togglePause`、`restart` 声明为 public slot；这些 slot 协调 `GameModel`，但不处理原始 Qt 键鼠事件。
- `GameApp` 作为组合根，以 `QObject::connect` 建立 `MainWindow -> GameSessionViewModel` 连接；App 不在 lambda 或回调中实现暂停、重开或输入规则。
- `GameSessionViewModel` 发出场景、HUD 和竞技场尺寸信号；`GameSceneViewModel` 转发场景/尺寸信号，`GameHudViewModel` 生成状态栏文本后发出状态与暂停信号。
- `GameApp` 将 Scene/HUD 的只读属性地址注入 `MainWindow`，并以 `QObject::connect` 把每个 ViewModel 信号连接到对应刷新 slot。View 通过 slot 调用 `update()` 或刷新相应 HUD 控件。

因此，`view/` 不包含具体 ViewModel 头文件，也不持有 ViewModel 指针；命令的业务实现仍位于 ViewModel/Model，而 App 仅负责对象装配和连接。

## 5. 借用、指针与生命周期

属性访问器、命令、通知回调、裸指针和引用都表示“借用”关系。不得把“优先使用指针而非引用”当成架构规则；应按语义选择：

- 必须存在、不可为空的短期参数可用引用；
- 可为空的依赖、观察者和可选绑定可用裸指针；
- 所有权用对象成员、`std::unique_ptr` 或其他明确的拥有者表示；
- `std::function` 捕获的引用同样是借用，生命周期必须被审查。

绑定建立时必须明确谁拥有对象、谁借用对象。销毁或重绑前，先断开 Qt 连接、移除观察者或清空回调；借用者必须先于其借出对象失效。当前栈式 `GameApp` 的声明顺序应保证 `MainWindow` 先析构，随后是各 `ViewModel`，最后才是 `GameModel`。

## 6. 游戏帧与输入流程

```text
键盘/鼠标事件
  -> View 保存局部输入状态并映射为 PlayerInput
  -> 已绑定命令
  -> GameSessionViewModel
  -> GameModel

GameLoop / App 帧触发
  -> GameSessionViewModel::advanceFrame(dt)
  -> GameModel::tick(dt)
  -> Model 通知 ViewModel
  -> ViewModel 通知 View
  -> View 重绘
```

`GameLoop` 属于 `app/` 的运行协调；它不应自行写游戏规则。`View` 不把键鼠状态推入 `ViewModel` 长期保存，`ViewModel` 也不应根据 Qt 原始事件作决定。

## 7. 当前项目的对应关系

| 职责 | 当前实现 |
| --- | --- |
| 规则与领域场景数据 | `GameModel` |
| 会话命令、Model 观察与快照暴露 | `GameSessionViewModel` |
| 场景/HUD 展示投影 | `GameSceneViewModel`、`GameHudViewModel` |
| 绘制、窗口与输入映射 | `GameWidget`、`MainWindow` |
| 对象创建、属性/命令/通知绑定与循环 | `GameApp`、`GameLoop` |

`GameSnapshot` 目前既描述领域状态，也恰好满足基础绘制所需。按课件规则，`GameSessionViewModel` 直接转发其只读副本是允许的；HUD 文本由 `GameHudViewModel` 转换生成。

## 8. 严格验收清单

每次修改后检查：

1. `View` 是否直接包含或调用了具体 `ViewModel` / `Model`？
2. `ViewModel` 是否保存原始键鼠状态、创建控件或绘制？
3. `Model` 是否依赖 Qt UI，或把规则移给 `ViewModel` / `View`？
4. 影响已暴露数据的 Model 改动，是否经由 `Model -> ViewModel -> View` 通知？
5. `View` 是否只通过属性、命令、通知三种绑定与 `ViewModel` 协作？
6. `App` 是否只装配和管理生命周期，而没有游戏规则、数据转换或通知处理逻辑？
7. `common/` 是否只保留跨层稳定契约？
8. 每个裸指针、引用和 lambda 捕获的借用关系，是否有清楚的拥有者、析构顺序和解绑策略？

任一项出现违规，才判定为不符合本项目的严格 MVVM 规范。

## 9. 课件示例的使用方式

- ex1/ex2 是 GUI 与窗口组织入门，不是 MVVM。
- ex3 是把数据直接放在 View 的初始实现，不是 MVVM。
- ex4 是 MVC：View 直接持有 Model。
- ex5/ex6 的 Book、Meitu 展示了属性、命令、通知三种绑定；它们是本项目最直接的绑定参考。
- ex5/ex6 的 Plane 使用课件所称的 MVFM 思路：地图数据可视作功能模型、精灵图片由 ViewModel 暴露。它说明“数据可绘制时无需强制转换”，但不要求本项目删除独立的规则 Model。
## Qt signal/slot notification policy (2026-07-14)

This project standardizes all ViewModel-to-View and ViewModel-to-ViewModel UI-state notifications on Qt signals and slots. Do not add `PropertyTrigger`, callback lists, notification cookies, or a `ViewPropertyId` dispatcher for new UI properties.

- ViewModels that publish UI changes inherit from `QObject`, declare a narrow signal for each observable concern (for example, `sceneChanged()`, `arenaSizeChanged()`, or `statusMessageChanged()`), and emit it after their exposed state has changed.
- Views expose focused refresh slots. `GameApp`, as the composition root, connects the signal to its target slot with `QObject::connect`; it does not implement gameplay rules inside a connection lambda.
- Use separate signals when different parts of the View can update independently. A generic "property changed" signal is reserved for cases where the changed property cannot be expressed more clearly.
- Qt signal/slot is the required notification mechanism for new Qt View/ViewModel communication. The Model remains free of QWidget or concrete View dependencies; its existing domain observer boundary is not a UI property-binding mechanism.
