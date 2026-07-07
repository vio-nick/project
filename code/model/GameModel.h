#pragma once

#include <string>

#include "../common/MathTypes.h"

enum class CourtSide
{
    Left,
    Right
};

struct PlayerInput
{
    bool move_left {};
    bool move_right {};
    bool jump {};
    bool hit {};
};

struct InputFrame
{
    PlayerInput left_player;
    PlayerInput right_player;
    bool reset {};
};

struct PlayerState
{
    CourtSide side { CourtSide::Left };
    Vec2 position {};
    Vec2 velocity {};
    bool on_ground { true };
    float hit_cooldown {};
};

struct ShuttleState
{
    Vec2 position {};
    Vec2 velocity {};
    bool attached_to_player { true };
    CourtSide attached_side { CourtSide::Left };
    CourtSide last_hitter { CourtSide::Left };
};

struct GameSnapshot
{
    static constexpr int score_limit = 7;

    int world_width {};
    int world_height {};
    float ground_y {};
    float net_x {};
    float net_top_y {};
    PlayerState left_player {};
    PlayerState right_player {};
    ShuttleState shuttle {};
    int left_score {};
    int right_score {};
    bool match_over {};
    std::string status_text;
    std::string control_text;
};

class GameModel
{
public:
    GameModel();

    void reset_match();
    void update(float delta_seconds, const InputFrame& current, const InputFrame& previous);

    const GameSnapshot& snapshot() const noexcept
    {
        return m_snapshot;
    }

private:
    static constexpr int kWorldWidth = 1280;
    static constexpr int kWorldHeight = 720;
    static constexpr float kGroundY = 620.0F;
    static constexpr float kNetX = kWorldWidth * 0.5F;
    static constexpr float kNetTopY = 360.0F;
    static constexpr float kPlayerHalfWidth = 34.0F;
    static constexpr float kPlayerHeight = 150.0F;
    static constexpr float kShuttleRadius = 11.0F;
    static constexpr float kMoveSpeed = 340.0F;
    static constexpr float kJumpVelocity = -690.0F;
    static constexpr float kGravity = 1650.0F;

    void reset_rally(CourtSide server);
    void update_player(PlayerState& player, const PlayerInput& input, float delta_seconds);
    void update_shuttle(float delta_seconds);
    void try_hit(PlayerState& player, const PlayerInput& current, const PlayerInput& previous);
    void resolve_net_collision();
    void resolve_point_if_needed();
    void attach_shuttle_to_server();
    PlayerState& player_for_side(CourtSide side) noexcept;
    const PlayerState& player_for_side(CourtSide side) const noexcept;

private:
    GameSnapshot m_snapshot {};
};
