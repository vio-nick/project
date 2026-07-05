
# 设计文档

## 第一轮迭代

显示书的信息，并且可以改变价格。

### 属性

| 类型         | ID                    |
|:-------------|:----------------------|
| std::string  | PROP_ID_BOOK_SERIAL   |
| std::string  | PROP_ID_BOOK_NAME     |
| std::string  | PROP_ID_BOOK_SUMMARY  |
| double       | PROP_ID_BOOK_PRICE    |

### 命令

| 名字         | 参数       | 返回值   |
|:-------------|:----------|:---------|
| ChangePrice  | double    | int      |

### common层

实现命令参数的接口类。命令参数类 PriceParameter 即 `TypeParameter<double>`。
实现触发器类。

```mermaid

classDiagram

class ICommandParameter {
	<<interface>>
}
class ICommandBase {
	<<interface>>
	exec(ICommandParameter *p) int*
}
ICommandBase ..> ICommandParameter

class TypeParameter~T~ {
	+T v
}

TypeParameter~T~ ..|> ICommandParameter

class PropertyTrigger {
	-std::vector~_notification~ m_vec_nf

	+clear() void
	+add(PropertyNotification pn, void *pv) uintptr_t
	+remove(uintptr_t cookie) void
	+fire(uint32_t id) void
}

```

### Model层

实现InfoModel类，提供BookInfo成员变量，并提供获取该变量的方法。
实现触发器，当数据成员被修改时触发通知。

```mermaid

classDiagram

class BookInfo {
	+std::string serial
	+std::string name
	+std::string summary
	+double price
}

class InfoModel {
	-PropertyTrigger m_trigger
	-BookInfo m_info

	+get_trigger() PropertyTrigger&
	+get_info() const BookInfo* |

	+change_price(double price) void
}

InfoModel *-- PropertyTrigger
InfoModel *-- BookInfo

```

### ViewModel层

实现BookViewModel类，提供InfoModel成员指针对象，提供设置该对象的方法。
提供属性需要的成员变量，暴露需要的各个属性。提供命令成员对象，及获取该对象接口的方法。
实现触发器和通知接收器，根据属性ID来转换数据，继续触发通知。

```mermaid

classDiagram

class BookViewModel {
	-std::shared_ptr~InfoModel~ m_sp_info_model

	-std::string m_price
	-ChangePriceCommand m_change_price_command
	-PropertyTrigger m_trigger

	+set_info_model(const std::shared_ptr~InfoModel~& sp) void

	+get_serial() const std::string* |
	+get_name() const std::string* |
	+get_summary() const std::string* |
	+get_price() const std::string* |

	+get_change_price_command() ICommandBase* |

	+get_trigger() PropertyTrigger&
	-notification_cb(uint32_t id, void *p) void$
}

class ChangePriceCommand {
	-BookViewModel *m_pvm

	+exec(ICommandParameter *p) int*
}
ChangePriceCommand ..|> ICommandBase
ChangePriceCommand o-- BookViewModel

BookViewModel o-- InfoModel
BookViewModel *-- ChangePriceCommand
BookViewModel *-- PropertyTrigger

```

### View层

实现MainWindow类，提供可绑定的属性成员变量和设置方法。
提供可绑定的命令成员变量和设置方法。
实现通知接收器，根据属性ID来更新界面。

```mermaid

classDiagram

class MainWindow {
	-const std::string* m_string_serial
	-const std::string* m_string_name
	-const std::string* m_string_summary
	-const std::string* m_string_price

	-ICommandBase* m_change_price_command

	+set_serial(const std::string *p) void
	+set_name(const std::string *p) void
	+set_summary(const std::string *p) void
	+set_price(const std::string *p) void

	+set_change_price_command(ICommandBase *p) void

	+get_notification() PropertyNotification
	-notification_cb(uint32_t id, void *p) void$

	-btn_change_cb(Fl_Widget *, void *) void$
	+update_ui() void
}

MainWindow o-- ICommandBase

```

### app层

实现BookApp类，提供InfoModel、BookViewModel和MainWindow的成员变量，在初始化方法中组装。

```mermaid

classDiagram

class BookApp {
	-MainWindow m_main_wnd
	-std::shared_ptr~BookViewModel~ m_sp_book_viewmodel
	-std::shared_ptr~InfoModel~ m_sp_info_model

	+initialize() bool
	+show_main_window() void
}

BookApp *-- MainWindow
BookApp o-- BookViewModel
BookApp o-- InfoModel

```

组装：

```

m_sp_book_viewmodel <-- m_sp_info_model
m_main_wnd <-- m_sp_book_viewmodel.get_serial
m_main_wnd <-- m_sp_book_viewmodel.get_name
m_main_wnd <-- m_sp_book_viewmodel.get_summary
m_main_wnd <-- m_sp_book_viewmodel.get_price
m_main_wnd <-- m_sp_book_viewmodel.get_change_price_command
m_sp_book_viewmodel <-- m_main_wnd.get_notification

```
