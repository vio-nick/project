# MVVM 架构说明

本文用于约束 `code/` 目录下的实际实现，明确本项目在 Qt Widgets + C++ 场景下如何落地 MVVM。本文以当前课程项目的实际规模为前提，强调分层边界清晰、依赖方向单向、通知链完整、输入职责明确。

## 1. 目标

本项目的 MVVM 目标不是“把类分成几个目录”这么简单，而是做到下面四点：

1. `Model` 只负责领域状态和游戏规则。
2. `ViewModel` 只负责把领域状态组织成界面可读数据，并提供逻辑操作命令。
3. `View` 只负责界面、绘制、键盘鼠标输入映射和局部输入状态。
4. `App` 只负责创建对象、注入依赖、管理生命周期。

如果某一层同时承担了多层职责，例如：

- `View` 直接改 `Model`
- `ViewModel` 里长期存放键盘/鼠标状态
- `App` 自己拼装快照内容
- `common/` 里堆放具体命令签名

那么都不符合本文要求。

## 2. 目录与依赖方向

推荐目录保持轻量：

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
  -> view
  -> viewmodel
  -> model

view -> common
viewmodel -> model -> common
viewmodel -> common
tests -> model / viewmodel / common
```

约束如下：

- `model/` 不能依赖 Qt 的窗口、控件、绘图和资源类型。
- `viewmodel/` 可以依赖 `model/`，不能依赖 `view/`。
- `view/` 不能依赖 `model/`。
- `view/` 不应直接 `#include` `viewmodel/` 的头文件；它只能接收 `App` 绑定给它的只读属性访问入口、命令入口和通知入口。
- `app/` 可以看见所有层，但不能承接游戏规则和表现层快照拼装。
- `common/` 只放跨层共享的稳定轻量契约。

## 3. common 层只放稳定共享契约

`common/` 适合放：

- 数学与基础值类型：`Vec2`、`Rect`、`Size`
- ID 和枚举：`PlayerId`、`GamePhase`
- 只读快照类型：`GameSnapshot`、`HudSnapshot`
- 纯数据输入结构：`PlayerInput`

`common/` 不适合放：

- 具体游戏规则
- Qt 视图对象
- 具体 ViewModel 命令签名
- 某个阶段临时使用、后续可能删除的命令类型

### 3.1 命令不应写在 common 层

这是本文的明确要求。

原因如下：

1. 命令属于具体 `ViewModel` 或具体 `Model` 的能力，不属于全局稳定共享契约。
2. 后续开发中，不同 `ViewModel` 会暴露不同命令；如果把命令类型写进 `common/`，当某个命令不再需要时，`common/` 会变成历史垃圾堆。
3. 命令的签名是装配边界的一部分。签名不一致时对象根本装配不起来，因此命令应该跟着具体提供者走，而不是提前提升到 `common/`。

因此：

- `common/` 中不要维护 `Commands.h` 这类具体命令集合。
- 命令应该定义在具体 `viewmodel/` 或 `model/` 中，或者直接作为具体类的方法暴露。
- 如果后续某个命令被删除，应当直接在对应的 `ViewModel` / `Model` 中删除，而不是长期保留在共享层。

## 4. 三种绑定

MVVM 的核心不是“多一层 ViewModel”，而是把 View 和 ViewModel 之间的交互约束成三类绑定：

1. 属性绑定
2. 命令绑定
3. 通知绑定

### 4.1 属性绑定

属性绑定回答“View 读什么”。

本项目推荐做法：

- `Model` 维护真实领域状态
- `ViewModel` 从 `Model` 构建只读快照或只读显示数据
- `View` 只读这些快照或显示数据

推荐模式：

```text
Model 状态
  -> ViewModel 生成 GameSnapshot / HudSnapshot / 文本状态
  -> View 只读这些结果进行绘制或显示
```

注意：

- 快照类型定义可以在 `common/`
- 快照内容的构建属于 `ViewModel`
- `App` 不负责拼快照
- `View` 不直接去查 `Model` 内部容器

### 4.2 命令绑定

命令绑定回答“View 如何表达用户意图”。

这里的关键点是：`View` 只能表达意图，不能决定规则结果。

例如：

- 暂停
- 重开
- 推进一帧
- 应用一个已经整理好的 `PlayerInput`

命令的归属：

- 界面发给逻辑层的命令，应由具体 `ViewModel` 提供
- 规则层内部命令，应由 `Model` 提供
- 不要把所有命令统一提升到 `common/`

### 4.3 通知绑定

通知绑定回答“数据什么时候刷新”。

本项目必须具备完整的两段通知链：

```text
Model -> ViewModel -> View
```

不能只有后一段，也不能完全依赖外部手工轮询去猜什么时候刷新。

#### Model -> ViewModel

`Model` 必须能通知 `ViewModel`：

- 状态变了
- 快照源变了
- phase 变了

可以使用：

- 虚函数观察者接口
- `std::function`
- 轻量观察者对象

对于纯 C++ `Model`，优先推荐：

- 虚函数观察者
- 或 `std::function` 回调

因为这样不需要把 `Model` 绑定到 Qt。

#### ViewModel -> View

`ViewModel` 必须能通知 `View`：

- 场景该重绘了
- HUD 文本更新了
- phase 更新了

Qt Widgets 下推荐：

- `signal / slot`

例如：

```cpp
signals:
    void sceneChanged();
    void hudChanged();
```

然后让 `View` 或 `App` 完成连接。

## 5. 输入职责必须留在 View 层

这是本文的另一个明确要求。

### 5.1 不要把键盘鼠标状态长期放在 ViewModel 中

`ViewModel` 不应该维护：

- `WASD` 是否按下
- 箭头键是否按下
- 鼠标左键是否按下
- 原始鼠标坐标
- 原始键盘事件语义

原因是：

1. 这些状态本质上属于界面输入状态，而不是领域状态。
2. 一旦把它们长期放进 `ViewModel`，`ViewModel` 就会和具体界面绑定。
3. 这样会让 `ViewModel` 逐渐变成“界面控制器”，而不是 MVVM 里的中间逻辑层。

### 5.2 View 层负责输入映射

`View` 应负责：

- 保存按键按下/抬起状态
- 保存当前鼠标瞄准方向或局部输入缓存
- 将键盘鼠标输入映射成领域输入结构或领域命令
- 通过 `App` 注入的访问器读取只读状态，而不是直接依赖具体 `ViewModel` 类

例如：

- `MainWindow` 可以维护上下左右和开火状态
- `GameWidget` 可以负责把鼠标位置换算成场景坐标
- `View` 再把这些内容整理成 `PlayerInput`
- 然后调用 `ViewModel` 的逻辑命令，例如 `applyPlayerInput(...)`

这样做时，`ViewModel` 处理的是“已经整理好的逻辑输入”，而不是原始界面输入。

## 6. 指针优先于引用的装配接口

本文对装配和绑定接口有一个额外约束：当接口用于跨层注入、绑定或读取共享对象时，优先使用指针，而不是引用。

### 6.1 原因

引用的问题：

1. 引用不能为空，覆盖范围不够广
2. 在很多绑定函数里，引用容易让人误以为“没有复制”，但实现内部常常还是会发生拷贝
3. 当希望直接绑定到原对象、或者明确表达“可为空”时，引用不够直观

指针的优点：

1. 可以表达“无对象”状态
2. 可以明确表示“绑定到这个现有对象”
3. 更适合装配层和观察层的依赖注入

因此推荐：

- `MainWindow(GameSceneViewModel* sceneVm, ...)`
- `GameWidget(GameSceneViewModel* sceneVm, ...)`
- `const GameSnapshot* scene() const`
- `const QSizeF* arenaSize() const`

### 6.2 生命周期要求

如果 `View` 保存了来自 `ViewModel` 的只读指针，`App` 必须保证：

```text
View 先析构
ViewModel 后析构
Model 最后析构
```

否则会出现悬空指针。

## 7. 各层职责

### 7.1 model/

`model/` 是规则层，负责“游戏真实发生了什么”。

应该负责：

- 玩家、敌人、子弹、掉落等领域状态
- `tick(dt)` 推进
- 碰撞、伤害、冷却、阶段切换
- 暂停/恢复等领域 phase
- 向 `ViewModel` 发出状态变化通知

不应该负责：

- Qt 绘图
- 控件布局
- 鼠标键盘事件
- 直接调用 `View` / `ViewModel` 的界面函数

### 7.2 viewmodel/

`viewmodel/` 是组织层，负责把规则层状态变成界面可消费的数据和命令。

应该负责：

- 调用 `Model`
- 从 `Model` 构建只读快照
- 暴露 HUD 文本、阶段状态、场景快照
- 接收 `Model` 通知后刷新自身输出
- 再通知 `View`

不应该负责：

- 长期保存键鼠状态
- 处理原始按键映射
- `QPainter` 绘制
- 控件创建和布局

### 7.3 view/

`view/` 是界面层，负责“用户看到什么、输入从哪里来”。

应该负责：

- Qt 控件创建和布局
- 键盘鼠标事件
- 原始输入状态缓存
- 坐标换算
- 读取 `ViewModel` 只读数据进行绘制
- 在收到通知后刷新界面

不应该负责：

- 游戏规则判断
- 直接修改 `Model`
- 把大段领域逻辑塞进 `paintEvent`

### 7.4 app/

`app/` 是装配层。

应该负责：

- 创建 `Model`
- 创建各个 `ViewModel`
- 创建 `View`
- 注入指针依赖
- 把只读属性访问器、命令和通知入口绑定到 `View`
- 管理对象生命周期

不应该负责：

- 拼装 `GameSnapshot`
- 编写游戏规则
- 承担 ViewModel 的通知转译逻辑主体

## 8. 推荐交互流程

推荐流程如下：

```text
View 接收输入
  -> 在 View 内部维护键盘/鼠标状态
  -> 整理出 PlayerInput 或逻辑命令
  -> 调用 ViewModel 命令

ViewModel 调用 Model
  -> Model 更新真实状态
  -> Model 通过观察者/回调通知 ViewModel
  -> ViewModel 重建只读输出
  -> ViewModel 发出 sceneChanged / hudChanged
  -> View 刷新
```

帧推进流程：

```text
App/GameLoop 触发 advanceFrame(dt)
  -> ViewModel 调用 Model.tick(dt)
  -> Model 更新状态
  -> Model 通知 ViewModel
  -> ViewModel 通知 View
  -> View 重绘
```

## 9. 当前仓库建议落地方式

结合当前项目，推荐使用下面的具体模式：

### 9.1 Model -> ViewModel

- `GameModel` 定义观察者接口，例如 `GameModelObserver`
- `GameSessionViewModel` 注册为观察者
- `GameModel` 在 `restart / pause / resume / tick / 位置变化` 后通知观察者

### 9.2 ViewModel -> View

- `GameSessionViewModel` 发出 `sceneChanged / hudChanged / arenaSizeChanged`
- `GameSceneViewModel` 和 `GameHudViewModel` 作为更细的投影视图模型继续转发或整理数据
- `MainWindow` / `GameWidget` 连接这些信号

### 9.3 输入

- `MainWindow` 保存上下左右和开火状态
- `GameWidget` 负责鼠标位置到场景坐标的映射
- `MainWindow` 基于当前场景快照计算瞄准方向
- `MainWindow` 组装 `PlayerInput`
- `GameSessionViewModel` 只接收 `applyPlayerInput(const PlayerInput*)`

## 10. 架构自检清单

修改代码前后，可以用下面的问题自检：

1. `View` 是否直接包含了 `model/` 头文件？
2. `ViewModel` 是否保存了键盘/鼠标按下状态？
3. `common/` 是否出现了某个具体页面或某个具体阶段专属命令？
4. `Model` 改变后，是否存在明确的 Model -> ViewModel 通知链？
5. `ViewModel` 改变后，是否存在明确的 ViewModel -> View 通知链？
6. `App` 是否在拼快照或承接游戏规则？
7. 跨层绑定接口是否优先使用了指针？
8. 如果 `View` 持有 `ViewModel` 的只读指针，生命周期顺序是否安全？

只要这些问题中有任意一项回答为“是，存在问题”，就说明实现还没有严格符合本文要求。
