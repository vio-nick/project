
#include "app/BookApp.h"

int main(int argc, char **argv)
{
	BookApp app;
	app.show_main_window();
	return Fl::run();
}
