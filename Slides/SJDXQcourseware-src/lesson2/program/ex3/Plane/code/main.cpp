
#include "MainWindow.h"

int main(int argc, char **argv)
{
	MainWindow wnd(600, 700, "Aircraft Battle");
	wnd.show(argc, argv);
	return Fl::run();
}
