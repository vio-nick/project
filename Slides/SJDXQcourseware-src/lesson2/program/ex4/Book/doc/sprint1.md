
# 设计文档

## 第一轮迭代

显示书的信息，并且可以改变价格。

### 属性

BookInfo类的实例。ID为`PROP_ID_BOOK_INFO`。

### common层

实现BookInfo类和触发器类。

```mermaid

classDiagram

class BookInfo {
	+std::string serial
	+std::string name
	+std::string summary
	+double price
}

class PropertyTrigger {
	-std::vector~_notification~ m_vec_nf

	+clear() void
	+add(PropertyNotification pn, void *pv) uintptr_t
	+remove(uintptr_t cookie) void
	+fire(uint32_t id) void
}

```

### Model层

实现InfoModel类，提供BookInfo成员变量，并暴露该属性。
实现触发器，当数据成员被修改时触发通知。

```mermaid

classDiagram

class InfoModel {
	-PropertyTrigger m_trigger
	-BookInfo m_info

	+get_trigger() PropertyTrigger&
	+get_info() const BookInfo&

	+change_price(double price) void
}

InfoModel *-- PropertyTrigger
InfoModel *-- BookInfo

```

### View层

实现MainWindow类，提供InfoModel成员指针对象，提供设置该对象的方法。
实现通知接收器，根据属性ID来更新界面显示。

```mermaid

classDiagram

class MainWindow {
	-std::shared_ptr~InfoModel~ m_sp_info_model

	+set_info_model(const std::shared_ptr~InfoModel~& sp) void
	-notification_cb(uint32_t id, void *p) void$

	-btn_change_cb(Fl_Widget *, void *) void$
	+update_ui() void
}

MainWindow o-- InfoModel

```

### app层

实现BookApp类，提供InfoModel和MainWindow的成员变量，在构造函数中组装。

```mermaid

classDiagram

class BookApp {
	-MainWindow m_main_wnd
	-std::shared_ptr~InfoModel~ m_sp_info_model

	+show_main_window() void
}

BookApp *-- MainWindow
BookApp o-- InfoModel

```

组装：

```

m_main_wnd <- m_sp_info_model

```
