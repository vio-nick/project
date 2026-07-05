
#ifndef __MAIN_WINDOW_H__
#define __MAIN_WINDOW_H__

#include "BookInfo.h"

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

private:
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
	//data
	BookInfo m_info;
};

#endif
