
#include "MainWindow.h"

#define BOARD_X  (5)
#define BOARD_Y  (5)
#define BOARD_W  (w - 5 - 5)
#define BOARD_H  (h - 50 - BOARD_Y)

MainWindow::MainWindow(int w, int h, const char *title) : Fl_Window(w, h, title),
					m_board(BOARD_X, BOARD_Y, BOARD_W, BOARD_H)
{
	end();
}

MainWindow::~MainWindow() noexcept
{
}
