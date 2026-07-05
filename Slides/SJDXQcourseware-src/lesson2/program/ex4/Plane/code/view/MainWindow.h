
#ifndef __MAIN_WINDOW_H__
#define __MAIN_WINDOW_H__

#include "widgets/BattleBoard.h"

#include "../model/GameModel.h"

class MainWindow : public Fl_Window
{
public:
	MainWindow(int w, int h, const char *title = nullptr);
	MainWindow(const MainWindow&) = delete;
	~MainWindow() noexcept;

	MainWindow& operator=(const MainWindow&) = delete;

	void set_game_model(GameModel* m)
	{
		m_game_model = m;
		m_game_model->add_notification(get_notification());
		m_board.set_map(m_game_model->get_map());
	}

protected:
	static void timeout_cb(void*);

protected:
	PropertyNotification get_notification();

private:
	BattleBoard m_board;

private:
	//model
	GameModel* m_game_model;
};

#endif
