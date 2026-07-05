
# 设计文档

## 第一轮迭代

显示游戏地图，在时钟的驱动下改变飞机位置。

### 属性

`AirMap`的实例，ID为`PROP_ID_MAP`。

### common层

实现精灵类型表示和位置地图类`AirMap`。

```mermaid

classDiagram

class ActorTypes {
	<<enumeration>>
	ACTOR_PLANE_RED
	ACTOR_PLANE_BLUE
	ACTOR_BULLET
}

class Actor {
	+int type |ActorTypes|
	+int x, y
}

class AirMap {
	-std::vector~Actor~ m_map

	+clear() void
	+get_size() size_t
	+get_at(size_t idx) Actor&
	+set_size(size_t size) void
	+append(const Actor& v) void
	+insert(size_t idx, const Actor& v) void
	+remove(size_t idx) void
}

AirMap "1" *-- "0..*" Actor
Actor --> ActorTypes

class PropertyTrigger {
	-std::vector~PropertyNotification~ m_vec_nf

	+clear_notifications() void
	+add_notification(PropertyNotification&& pn) uintptr_t
	+remove_notification(uintptr_t cookie) void
	#fire(uint32_t id) void
}

```

### Model层

实现GameModel类，提供游戏地图成员变量，并暴露该属性。
实现触发器，当数据成员被修改时触发通知。

```mermaid

classDiagram

class GameModel {
	-AirMap m_map

	+get_map() const AirMap* |

	+next_step() void
}

GameModel --|> PropertyTrigger
GameModel *-- AirMap

```

### View层

实现游戏展示控件BattleBoard类，提供地图数据指针成员变量，提供设置该变量的方法。
实现MainWindow类，提供GameModel成员指针变量，提供设置该变量的方法，
并提供BattleBoard类的成员变量。实现通知接收器，根据属性ID更新界面显示。
同时，实现时钟回调函数。

```mermaid

classDiagram

class BattleBoard {
	-const AirMap* m_pmap
	-Fl_PNG_Image* m_img_plane_red
	-Fl_PNG_Image* m_img_plane_blue
	-Fl_PNG_Image* m_img_bullet

	+set_map(const AirMap* pmap) void
	#draw() void*
}

BattleBoard --|> Fl_Group
BattleBoard o-- AirMap

class MainWindow {
	-GameModel* m_game_model
	-BattleBoard m_board

	+set_game_model(GameModel* m) void
	#get_notification() PropertyNotification
	#timeout_cb(void*) void$
}

MainWindow o-- GameModel
MainWindow *-- BattleBoard

```

### app层

实现AirApp类，提供GameModel和MainWindow的成员变量，在构造函数中组装。

```mermaid

classDiagram

class AirApp {
	-MainWindow m_main_wnd
	-GameModel m_game_model

	+show_main_window() void
}

AirApp *-- MainWindow
AirApp *-- GameModel

```

组装：

```

m_main_wnd <- m_game_model

```
