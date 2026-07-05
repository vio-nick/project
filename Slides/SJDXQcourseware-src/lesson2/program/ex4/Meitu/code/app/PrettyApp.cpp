
#include "PrettyApp.h"

PrettyApp::PrettyApp() : m_main_wnd(800, 700, "Mei Tu")
{
	//binding
	m_main_wnd.set_image_model(&m_image_model);
}
