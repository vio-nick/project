
#include "AirApp.h"

AirApp::AirApp() : m_main_wnd(600, 700, "Aircraft Battle")
{
	//binding
	m_main_wnd.set_game_model(&m_game_model);
}
