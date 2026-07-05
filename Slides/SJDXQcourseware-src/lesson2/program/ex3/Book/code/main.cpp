
#include "MainWindow.h"

int main(int argc, char **argv)
{
	MainWindow wnd(640, 480, "Book House");
	wnd.show(argc, argv);
	return Fl::run();
}
