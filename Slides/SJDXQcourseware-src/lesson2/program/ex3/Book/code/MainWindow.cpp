
#include "MainWindow.h"

#define BOX_SERIAL_X  (5)
#define BOX_SERIAL_Y  (5)
#define BOX_SERIAL_W  (100)
#define BOX_SERIAL_H  (25)

#define INPUT_SERIAL_X  (BOX_SERIAL_X + BOX_SERIAL_W + 5)
#define INPUT_SERIAL_Y  (BOX_SERIAL_Y)
#define INPUT_SERIAL_W  (w - 5 - INPUT_SERIAL_X)
#define INPUT_SERIAL_H  (BOX_SERIAL_H)

#define BOX_NAME_X  (5)
#define BOX_NAME_Y  (BOX_SERIAL_Y + BOX_SERIAL_H + 5)
#define BOX_NAME_W  (100)
#define BOX_NAME_H  (25)

#define INPUT_NAME_X  (BOX_NAME_X + BOX_NAME_W + 5)
#define INPUT_NAME_Y  (BOX_NAME_Y)
#define INPUT_NAME_W  (w - 5 - INPUT_NAME_X)
#define INPUT_NAME_H  (BOX_NAME_H)

#define BOX_SUMMARY_X  (5)
#define BOX_SUMMARY_Y  (BOX_NAME_Y + BOX_NAME_H + 5)
#define BOX_SUMMARY_W  (100)
#define BOX_SUMMARY_H  (25)

#define EDIT_SUMMARY_X  (BOX_SUMMARY_X + BOX_SUMMARY_W + 5)
#define EDIT_SUMMARY_Y  (BOX_SUMMARY_Y)
#define EDIT_SUMMARY_W  (w - 5 - EDIT_SUMMARY_X)
#define EDIT_SUMMARY_H  (200)

#define BOX_PRICE_H  (25)
#define BOX_PRICE_X  (5)
#define BOX_PRICE_Y  (h - 5 - BOX_PRICE_H)
#define BOX_PRICE_W  (100)

#define INPUT_PRICE_X  (BOX_PRICE_X + BOX_PRICE_W + 5)
#define INPUT_PRICE_Y  (BOX_PRICE_Y)
#define INPUT_PRICE_W  (w - 5 - INPUT_PRICE_X)
#define INPUT_PRICE_H  (BOX_PRICE_H)

MainWindow::MainWindow(int w, int h, const char *title) : Fl_Window(w, h, title),
					m_box_serial(BOX_SERIAL_X, BOX_SERIAL_Y, BOX_SERIAL_W, BOX_SERIAL_H, "serial:"),
					m_input_serial(INPUT_SERIAL_X, INPUT_SERIAL_Y, INPUT_SERIAL_W, INPUT_SERIAL_H),
					m_box_name(BOX_NAME_X, BOX_NAME_Y, BOX_NAME_W, BOX_NAME_H, "name:"),
					m_input_name(INPUT_NAME_X, INPUT_NAME_Y, INPUT_NAME_W, INPUT_NAME_H),
					m_box_summary(BOX_SUMMARY_X, BOX_SUMMARY_Y, BOX_SUMMARY_W, BOX_SUMMARY_H, "summary:"),
					m_editor_summary(EDIT_SUMMARY_X, EDIT_SUMMARY_Y, EDIT_SUMMARY_W, EDIT_SUMMARY_H),
					m_box_price(BOX_PRICE_X, BOX_PRICE_Y, BOX_PRICE_W, BOX_PRICE_H, "price:"),
					m_input_price(INPUT_PRICE_X, INPUT_PRICE_Y, INPUT_PRICE_W, INPUT_PRICE_H)
{
	end();

	m_input_serial.value(m_info.serial.c_str());
	m_input_name.value(m_info.name.c_str());
	m_buffer_summary.text(m_info.summary.c_str());
	m_editor_summary.buffer(m_buffer_summary);
	m_input_price.value(std::to_string(m_info.price).c_str());
}
