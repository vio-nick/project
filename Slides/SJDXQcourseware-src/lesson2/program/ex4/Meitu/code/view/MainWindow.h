
#ifndef __MAIN_WINDOW_H__
#define __MAIN_WINDOW_H__

#include "../model/ImageModel.h"

class MainWindow : public Fl_Window,
		public IPropertyNotification
{
public:
	MainWindow(int w, int h, const char *title = nullptr);
	MainWindow(const MainWindow&) = delete;
	~MainWindow() noexcept;

	MainWindow& operator=(const MainWindow&) = delete;

//methods

	void set_image_model(ImageModel* m)
	{
		m_image_model = m;
		m_image_model->get_trigger().add(static_cast<IPropertyNotification *>(this));
	}

protected:
	//interface
	void on_property_changed(uint32_t id) override;

private:
	//callbacks
	static void btn_load_cb(Fl_Widget *, void *);

private:
	Fl_Button m_btn_load;
	Fl_Box m_box;

private:
	//data
	Fl_RGB_Image *m_image;

	//model
	ImageModel *m_image_model;
};

#endif
