
#ifndef __GAME_MODEL_H__
#define __GAME_MODEL_H__

#include "../common/frame.h"
#include "../common/air_map.h"

class GameModel : public PropertyTrigger
{
public:
	GameModel();
	GameModel(const GameModel&) = delete;
	~GameModel() noexcept
	{
	}

	GameModel& operator=(const GameModel&) = delete;

	const AirMap* get_map() const noexcept
	{
		return &m_map;
	}

	void next_step();

private:
	AirMap m_map;
};

#endif
