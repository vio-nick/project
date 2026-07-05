
#ifndef __BATTLE_BOARD_H__
#define __BATTLE_BOARD_H__

#include "../../common/air_map.h"

class BattleBoard : public Fl_Group
{
private:
	typedef Fl_Group  BaseClass;

public:
	BattleBoard(int x, int y, int w, int h, const char *l = nullptr);
	BattleBoard(const BattleBoard&) = delete;
	~BattleBoard() noexcept;

	BattleBoard& operator=(const BattleBoard&) = delete;

	void set_map(const AirMap* pmap) noexcept
	{
		m_pmap = pmap;
	}

protected:
	void draw() override;

private:
	Fl_Box m_box_plane;

private:
	//data
	Fl_PNG_Image* m_img_plane_red;
	Fl_PNG_Image* m_img_plane_blue;
	Fl_PNG_Image* m_img_bullet;

	//properties
	const AirMap* m_pmap;
};

#endif
