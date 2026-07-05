
#include "BattleBoard.h"

#define BOX_PLANE_X  (x + 10)
#define BOX_PLANE_Y  (y + 10)
#define BOX_PLANE_W  (90)
#define BOX_PLANE_H  (90)

BattleBoard::BattleBoard(int x, int y, int w, int h, const char *l) : BaseClass(x, y, w, h, l),
					m_box_plane(BOX_PLANE_X, BOX_PLANE_Y, BOX_PLANE_W, BOX_PLANE_H)
{
	end();

	box(FL_NO_BOX);

	m_box_plane.box(FL_NO_BOX);

	//data
	char buffer[FL_PATH_MAX];
	fl_getcwd(buffer, FL_PATH_MAX);
	std::string str(buffer);
	if (str.back() != '/' && str.back() != '\\')
		str += '/';
	str += "assets/";
	m_img_plane_red = new Fl_PNG_Image((str + "plane_red.png").c_str());
	m_img_plane_blue = new Fl_PNG_Image((str + "plane_blue.png").c_str());
	m_img_bullet = new Fl_PNG_Image((str + "bullet.png").c_str());

	//set
	m_box_plane.image(m_img_plane_red);
}

BattleBoard::~BattleBoard() noexcept
{
	delete m_img_plane_red;
	delete m_img_plane_blue;
	delete m_img_bullet;
}

void BattleBoard::draw()
{
	fl_rectf(x(), y(), w(), h(), FL_CYAN);
	m_img_plane_blue->draw(x() + 100, y() + 100);
	m_img_bullet->draw(x() + 50, y() + 200);
	//base
	BaseClass::draw_children();
}
