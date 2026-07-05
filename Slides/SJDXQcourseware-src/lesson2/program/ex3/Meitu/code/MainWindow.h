
#ifndef __MAIN_WINDOW_H__
#define __MAIN_WINDOW_H__

class MainWindow : public Fl_Window
{
public:
	MainWindow(int w, int h, const char *title = nullptr);
	MainWindow(const MainWindow&) = delete;
	~MainWindow() noexcept;

	MainWindow& operator=(const MainWindow&) = delete;

private:
	//callbacks
	static void btn_load_cb(Fl_Widget *, void *);

private:
	Fl_Button m_btn_load;
	Fl_Box m_box;

private:
	//data
	Fl_RGB_Image *m_image;
};

#endif
