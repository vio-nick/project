
#include "MainWindow.h"

int main(int argc, char **argv)
{
	MainWindow wnd(340, 180);
	wnd.show(argc, argv);
	return Fl::run();
}
