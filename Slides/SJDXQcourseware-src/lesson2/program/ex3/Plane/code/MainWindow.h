
#ifndef __MAIN_WINDOW_H__
#define __MAIN_WINDOW_H__

#include "BattleBoard.h"

class MainWindow : public Fl_Window
{
public:
	MainWindow(int w, int h, const char *title = nullptr);
	MainWindow(const MainWindow&) = delete;
	~MainWindow() noexcept;

	MainWindow& operator=(const MainWindow&) = delete;

private:
	BattleBoard m_board;
};

#endif
