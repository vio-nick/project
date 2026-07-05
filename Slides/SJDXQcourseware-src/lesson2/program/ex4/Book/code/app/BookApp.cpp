
#include "BookApp.h"

BookApp::BookApp() : m_main_wnd(640, 480, "Book House"),
		m_sp_info_model(std::make_shared<InfoModel>())
{
	//binding
	m_main_wnd.set_info_model(m_sp_info_model);
	//update ui
	m_main_wnd.update_ui();
}
