
#include "../common/image_convert.h"
#include "../common/property_ids.h"

#include "MainWindow.h"

#define BTN_LOAD_X  (5)
#define BTN_LOAD_Y  (5)
#define BTN_LOAD_W  (80)
#define BTN_LOAD_H  (25)

#define BOX_X  (5)
#define BOX_Y  (BTN_LOAD_Y + BTN_LOAD_H + 5)
#define BOX_W  (w - 5 - 5)
#define BOX_H  (h - 10 - BOX_Y)

MainWindow::MainWindow(int w, int h, const char *title) : Fl_Window(w, h, title),
					m_btn_load(BTN_LOAD_X, BTN_LOAD_Y, BTN_LOAD_W, BTN_LOAD_H, "Load"),
					m_box(BOX_X, BOX_Y, BOX_W, BOX_H)
{
	end();

	m_btn_load.callback(&btn_load_cb, this);

	//data
	m_image = nullptr;

	//model
	m_image_model = nullptr;
}
MainWindow::~MainWindow() noexcept
{
	delete m_image;
}

//interface

void MainWindow::on_property_changed(uint32_t id)
{
	switch (id) {
	case PROP_ID_IMAGE:
		{
			delete m_image;
			const ImageDataT<ColorPixel> *pd = m_image_model->get_data();
			m_image = ImageConvertHelper::to_fl_image(pd->get_address(), pd->get_width(), pd->get_height(), sizeof(ColorPixel));
			m_box.image(m_image);
			m_box.redraw();
		}
		break;
	default:
		break;
	}
}

//callbacks

void MainWindow::btn_load_cb(Fl_Widget *, void *pv)
{
	MainWindow *pThis = (MainWindow *)pv;

	Fl_Native_File_Chooser dlg;
	dlg.title("Pick a png file");
	dlg.type(Fl_Native_File_Chooser::BROWSE_FILE);
	dlg.filter("PNG\t*.png");
	if (dlg.show() == 0) {
		if (pThis->m_image_model != nullptr) {
			if (!pThis->m_image_model->load(dlg.filename())) {
				fl_alert("Cannot open file!");
				return ;
			}
		}
	}
}
