
#ifndef __BATTLE_BOARD_H__
#define __BATTLE_BOARD_H__

class BattleBoard : public Fl_Group
{
private:
	typedef Fl_Group  BaseClass;

public:
	BattleBoard(int x, int y, int w, int h, const char *l = nullptr);
	BattleBoard(const BattleBoard&) = delete;
	~BattleBoard() noexcept;

	BattleBoard& operator=(const BattleBoard&) = delete;

protected:
	void draw() override;

private:
	Fl_Box m_box_plane;

private:
	//data
	Fl_PNG_Image* m_img_plane_red;
	Fl_PNG_Image* m_img_plane_blue;
	Fl_PNG_Image* m_img_bullet;
};

#endif
