
#include "MainWindow.h"

int main(int argc, char **argv)
{
	MainWindow wnd(800, 700, "Mei Tu");
	wnd.show(argc, argv);
	return Fl::run();
}
