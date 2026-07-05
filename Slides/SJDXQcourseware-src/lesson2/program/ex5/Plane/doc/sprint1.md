
# 设计文档

## 第一轮迭代

显示游戏地图，在时钟的驱动下改变飞机位置。

### 属性

`AirMap`的实例，ID为`PROP_ID_MAP`。
三种精灵图片的实例，因为它们不会发生改变，所以它们不需要ID。

### 命令

| 名字         | 参数         | 返回值   |
|:-------------|:------------|:---------|
| next_step    | int         | void     |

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

### ViewModel层

实现GameViewModel类，提供游戏地图成员变量，并暴露该属性。
实现触发器，当数据成员被修改时触发通知。
提供命令的实现，提供获取该命令对象的方法。
实现SpiritViewModel类，提供精灵图像的成员变量，并暴露这些属性。

```mermaid

classDiagram

class GameViewModel {
	-AirMap m_map

	+get_map() const AirMap* |
	+get_next_step_command() std::function~void(int)~

	+next_step(int turn) void
}
GameViewModel --|> PropertyTrigger
GameViewModel *-- AirMap

class SpiritViewModel {
	-std::unique_ptr~Fl_PNG_Image~ m_up_plane_red
	-std::unique_ptr~Fl_PNG_Image~ m_up_plane_blue
	-std::unique_ptr~Fl_PNG_Image~ m_up_bullet

	+get_plane_red() const std::unique_ptr~Fl_PNG_Image~* |
	+get_plane_blue() const std::unique_ptr~Fl_PNG_Image~* |
	+get_bullet() const std::unique_ptr~Fl_PNG_Image~* |

	+initialize() bool
}

```

### View层

实现游戏展示控件BattleBoard类，提供地图数据指针成员变量，提供设置该变量的方法。
提供精灵图片的成员变量，提供设置它们的方法。
实现MainWindow类，提供BattleBoard类的成员变量。
提供可绑定的命令成员变量和设置方法。
实现通知接收器，根据属性ID更新界面显示。
同时，实现时钟回调函数。

```mermaid

classDiagram

class BattleBoard {
	-const AirMap* m_pmap
	-const std::unique_ptr~Fl_PNG_Image~* m_img_plane_red
	-const std::unique_ptr~Fl_PNG_Image~* m_img_plane_blue
	-const std::unique_ptr~Fl_PNG_Image~* m_img_bullet

	+set_map(const AirMap* pmap) void
	+set_plane_red(const std::unique_ptr~Fl_PNG_Image~* p) void
	+set_plane_blue(const std::unique_ptr~Fl_PNG_Image~* p) void
	+set_bullet(const std::unique_ptr~Fl_PNG_Image~* p) void

	#draw() void*
}
BattleBoard --|> Fl_Group
BattleBoard o-- AirMap

class MainWindow {
	-BattleBoard m_board
	-std::function~void(int)~ m_next_step_command

	+get_board() BattleBoard&

	+set_next_step_command(std::function~void(int)~&& pn) void
	+get_notification() PropertyNotification

	#timeout_cb(void*) void$
}
MainWindow *-- BattleBoard

```

### app层

实现AirApp类，提供GameViewModel、SpiritViewModel和MainWindow的成员变量，在初始化方法中组装。

```mermaid

classDiagram

class AirApp {
	-MainWindow m_main_wnd
	-GameViewModel m_game_viewmodel
	-SpiritViewModel m_spirit_viewmodel

	+initialize() bool

	+show_main_window() void
}
AirApp *-- MainWindow
AirApp *-- GameViewModel
AirApp *-- SpiritViewModel

```

组装：

```

m_main_wnd.get_board <-- m_game_viewmodel.get_map
m_main_wnd.get_board <-- m_spirit_viewmodel.get_plane_red
m_main_wnd.get_board <-- m_spirit_viewmodel.get_plane_blue
m_main_wnd.get_board <-- m_spirit_viewmodel.get_bullet
m_main_wnd <-- m_game_viewmodel.get_next_step_command
m_game_viewmodel <-- m_main_wnd.get_notification

```
