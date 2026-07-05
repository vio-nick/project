
# 设计文档

## 第一轮迭代

加载和显示图片。

### 属性

`ImageDataT<ColorPixel>`的实例，ID为`PROP_ID_IMAGE`。

### common层

实现几种表示像素值的结构，实现图像数据模板类`ImageDataT<T>`，
以及图像数据转换助手类`ImageConvertHelper`。
实现触发器类。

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

```

### Model层

实现ImageModel类，提供图像数据成员变量，并暴露该属性。
实现触发器，当数据成员被修改时触发通知。

```mermaid

classDiagram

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

### View层

实现MainWindow类，提供ImageModel成员指针对象，提供设置该对象的方法。
另外提供FLTK用于绘制的Fl_RGB_Image指针对象。
实现通知接收器，根据属性ID将图像数据转化为可显示的数据，并更新界面显示。

```mermaid

classDiagram

class MainWindow {
	-ImageModel *m_image_model
	-Fl_RGB_Image *m_image

	+set_image_model(ImageModel* m) void
	#on_property_changed(uint32_t id) void*

	-btn_load_cb(Fl_Widget *, void *) void$
}

MainWindow o-- ImageModel
MainWindow ..|> IPropertyNotification

```

### app层

实现PrettyApp类，提供ImageModel和MainWindow的成员变量，在构造函数中组装。

```mermaid

classDiagram

class PrettyApp {
	-MainWindow m_main_wnd
	-ImageModel m_image_model

	+show_main_window() void
}
PrettyApp *-- MainWindow
PrettyApp *-- ImageModel

```

组装：

```

m_main_wnd <- m_image_model

```
