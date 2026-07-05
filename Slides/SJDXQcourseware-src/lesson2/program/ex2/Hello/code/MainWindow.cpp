
#include "MainWindow.h"

MainWindow::MainWindow(int w, int h, const char *title) : Fl_Window(w, h, title),
					m_box(20, 40, 300, 100, "Hello, World!")
{
	end();

	m_box.box(FL_UP_BOX);
	m_box.labelfont(FL_BOLD + FL_ITALIC);
	m_box.labelsize(36);
	m_box.labeltype(FL_SHADOW_LABEL);
}
