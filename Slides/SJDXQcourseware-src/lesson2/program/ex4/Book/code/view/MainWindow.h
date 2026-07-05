
#ifndef __MAIN_WINDOW_H__
#define __MAIN_WINDOW_H__

#include "../model/InfoModel.h"

class MainWindow : public Fl_Window
{
public:
	MainWindow(int w, int h, const char *title = NULL);
	MainWindow(const MainWindow&) = delete;
	~MainWindow() noexcept
	{
		m_editor_summary.buffer(NULL);
	}

	MainWindow& operator=(const MainWindow&) = delete;

//methods

	void set_info_model(const std::shared_ptr<InfoModel>& sp)
	{
		m_sp_info_model = sp;
		m_sp_info_model->get_trigger().add(&notification_cb, this);
	}

	void update_ui();

private:
//callbacks
	static void btn_change_cb(Fl_Widget *, void *);

//notification
	static void notification_cb(uint32_t id, void *p);

private:
	Fl_Button m_btn_change;
	Fl_Box m_box_serial;
	Fl_Input m_input_serial;
	Fl_Box m_box_name;
	Fl_Input m_input_name;
	Fl_Box m_box_summary;
	Fl_Text_Editor m_editor_summary;
	Fl_Box m_box_price;
	Fl_Input m_input_price;

	//for Fl_Text_Editor
	Fl_Text_Buffer m_buffer_summary;

private:
	//model
	std::shared_ptr<InfoModel> m_sp_info_model;
};

#endif
