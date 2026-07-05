
# 设计文档

## 第一轮迭代

加载和显示图片。

### 属性

`Fl_RGB_Image`的指针实例，ID为`PROP_ID_IMAGE`。

### 命令

| 名字         | 参数          | 返回值   |
|:-------------|:-------------|:---------|
| load         | const char*  | int      |

### common层

实现命令接口类。实现触发器类。

```mermaid

classDiagram

class IPropertyNotification {
	<<interface>>
	on_property_changed(uint32_t id) void*
}

class PropertyTrigger {
	-std::vector~IPropertyNotification *~ m_vec_nf

	+clear() void
	+add(IPropertyNotification *pn) uintptr_t
	+remove(uintptr_t cookie) void
	+fire(uint32_t id) void
}
PropertyTrigger o-- IPropertyNotification

class ICommandBase {
	<<interface>>
	exec(const std::any& v) int*
}

```

### Model层

实现几种表示像素值的结构，实现图像数据模板类`ImageDataT<T>`，
以及图像数据转换助手类`ImageConvertHelper`。
实现ImageModel类，提供图像数据成员变量，并提供获取该成员变量的方法。
实现触发器，当数据成员被修改时触发通知。

```mermaid

classDiagram

class GrayPixel {
	+uint8_t g
}
class Gray2Pixel {
	+uint8_t g
	+uint8_t a
}
class ColorPixel {
	+uint8_t r
	+uint8_t g
	+uint8_t b
}
class Color2Pixel {
	+uint8_t r
	+uint8_t g
	+uint8_t b
	+uint8_t a
}

class ImageDataT~T~ {
	-std::vector~T~ m_buffer
	-size_t m_w, m_h

	+is_null() bool
	+get_address() T* |
	+get_width() size_t
	+get_height() size_t

	+clear() void
	+set_size(size_t w, size_t h) void
	+copy_from(const ImageDataT~T~& src) void
}

class ImageConvertHelper {
	+fill_image_data(const Fl_RGB_Image &img, void *pdata) void$
	+to_fl_image(const void *pdata, size_t w, size_t h, size_t depth) Fl_RGB_Image *$
}

class ImageModel {
	-PropertyTrigger m_trigger
	-ImageDataT~ColorPixel~ m_data

	+get_trigger() PropertyTrigger&
	+get_data() const ImageDataT<ColorPixel> * |

	+load(const char *file) bool
}

ImageModel *-- PropertyTrigger
ImageModel *-- ImageDataT~ColorPixel~

```

### ViewModel层

实现ImageViewModel类，提供ImageModel成员指针对象，提供设置该对象的方法。
提供属性需要的成员变量，暴露需要的属性。
以命令实现类为基类，提供获取该命令对象接口的方法。
实现触发器和通知接收器，根据属性ID来转换数据，继续触发通知。

```mermaid

classDiagram

class ImageViewModel {
	-ImageModel *m_image_model

	-Fl_RGB_Image *m_pimage
	-PropertyTrigger m_trigger

	+set_image_model(ImageModel* m) void

	+get_image() const Fl_RGB_Image*const* |
	+get_load_command() ICommandBase* |

	+get_trigger() PropertyTrigger&
	+get_notification() IPropertyNotification* |

	-on_property_changed(uint32_t id) void*
	-convert_image_data(const ImageDataT~ColorPixel~ *pd) void
}

ImageViewModel ..|> IPropertyNotification
ImageViewModel --|> LoadCommand~ImageViewModel~
ImageViewModel o-- ImageModel
ImageViewModel *-- PropertyTrigger
ImageViewModel ..> ICommandBase
ImageViewModel ..> ImageDataT~ColorPixel~

class LoadCommand~T~ {
	+exec(const std::any& v) int*
}
LoadCommand~T~ ..|> ICommandBase

```

### View层

实现MainWindow类，提供可绑定的属性成员变量和设置方法。
提供可绑定的命令成员变量和设置方法。
实现通知接收器，根据属性ID来更新界面。

```mermaid

classDiagram

class MainWindow {
	-const Fl_RGB_Image*const* m_ppimage
	-ICommandBase *m_load_command

	+set_image(const Fl_RGB_Image*const* pp) void
	+set_load_command(ICommandBase *p) void
	+get_notification() IPropertyNotification* |

	#on_property_changed(uint32_t id) void*
	-btn_load_cb(Fl_Widget *, void *) void$
}

MainWindow ..|> IPropertyNotification
MainWindow o-- ICommandBase

```

### app层

实现PrettyApp类，提供ImageModel、ImageViewModel和MainWindow的成员变量，在构造函数中组装。

```mermaid

classDiagram

class PrettyApp {
	-MainWindow m_main_wnd
	-ImageViewModel m_image_viewmodel
	-ImageModel m_image_model

	+show_main_window() void
}

PrettyApp *-- MainWindow
PrettyApp *-- ImageViewModel
PrettyApp *-- ImageModel

```

组装：

```

m_image_viewmodel <-- m_image_model
m_main_wnd <-- m_image_viewmodel.get_image
m_main_wnd <-- m_image_viewmodel.get_load_command
m_image_model <-- m_image_viewmodel.get_notification
m_image_viewmodel <-- m_main_wnd.get_notification

```
