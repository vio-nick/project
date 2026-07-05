
#ifndef __AIR_APP_H__
#define __AIR_APP_H__

#include "../view/MainWindow.h"

class AirApp
{
public:
	AirApp();
	AirApp(const AirApp&) = delete;
	~AirApp() noexcept
	{
	}

	AirApp& operator=(const AirApp&) = delete;

	void show_main_window()
	{
		m_main_wnd.show();
	}

private:
	MainWindow m_main_wnd;
	GameModel m_game_model;
};

#endif
