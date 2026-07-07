#include "GameModel.h"

#include <algorithm>
#include <cmath>

namespace
{
float clamp_value(float value, float min_value, float max_value) noexcept
{
    return std::max(min_value, std::min(value, max_value));
}

float length_squared(Vec2 value) noexcept
{
    return value.x * value.x + value.y * value.y;
}
}

GameModel::GameModel()
{
    m_snapshot.world_width = kWorldWidth;
    m_snapshot.world_height = kWorldHeight;
    m_snapshot.ground_y = kGroundY;
    m_snapshot.net_x = kNetX;
    m_snapshot.net_top_y = kNetTopY;
    m_snapshot.control_text =
        "P1: A/D move, W jump, S hit | P2: Left/Right move, Up jump, Down hit | R reset";

    reset_match();
}

void GameModel::reset_match()
{
    m_snapshot.left_score = 0;
    m_snapshot.right_score = 0;
    m_snapshot.match_over = false;
    reset_rally(CourtSide::Left);
}

void GameModel::update(float delta_seconds, const InputFrame& current, const InputFrame& previous)
{
    if (current.reset && !previous.reset) {
        reset_match();
        return;
    }

    if (m_snapshot.match_over) {
        attach_shuttle_to_server();
        return;
    }

    update_player(m_snapshot.left_player, current.left_player, delta_seconds);
    update_player(m_snapshot.right_player, current.right_player, delta_seconds);

    try_hit(m_snapshot.left_player, current.left_player, previous.left_player);
    try_hit(m_snapshot.right_player, current.right_player, previous.right_player);

    if (!m_snapshot.shuttle.attached_to_player) {
        update_shuttle(delta_seconds);
        resolve_net_collision();
        resolve_point_if_needed();
    } else {
        attach_shuttle_to_server();
    }
}

void GameModel::reset_rally(CourtSide server)
{
    m_snapshot.left_player = {
        .side = CourtSide::Left,
        .position = { 240.0F, kGroundY },
        .velocity = {},
        .on_ground = true,
        .hit_cooldown = 0.0F
    };
    m_snapshot.right_player = {
        .side = CourtSide::Right,
        .position = { 1040.0F, kGroundY },
        .velocity = {},
        .on_ground = true,
        .hit_cooldown = 0.0F
    };

    m_snapshot.shuttle = {
        .position = {},
        .velocity = {},
        .attached_to_player = true,
        .attached_side = server,
        .last_hitter = server
    };

    m_snapshot.status_text = server == CourtSide::Left
        ? "Player 1 serves. Press S to start the rally."
        : "Player 2 serves. Press Down to start the rally.";

    attach_shuttle_to_server();
}

void GameModel::update_player(PlayerState& player, const PlayerInput& input, float delta_seconds)
{
    const float direction = (input.move_right ? 1.0F : 0.0F) - (input.move_left ? 1.0F : 0.0F);
    player.velocity.x = direction * kMoveSpeed;

    if (input.jump && player.on_ground) {
        player.velocity.y = kJumpVelocity;
        player.on_ground = false;
    }

    player.velocity.y += kGravity * delta_seconds;
    player.position = player.position + player.velocity * delta_seconds;

    const float min_x = player.side == CourtSide::Left ? 60.0F : (kNetX + 70.0F);
    const float max_x = player.side == CourtSide::Left ? (kNetX - 70.0F) : (kWorldWidth - 60.0F);
    player.position.x = clamp_value(player.position.x, min_x, max_x);

    if (player.position.y >= kGroundY) {
        player.position.y = kGroundY;
        player.velocity.y = 0.0F;
        player.on_ground = true;
    }

    player.hit_cooldown = std::max(0.0F, player.hit_cooldown - delta_seconds);
}

void GameModel::update_shuttle(float delta_seconds)
{
    m_snapshot.shuttle.velocity.y += kGravity * 0.72F * delta_seconds;
    m_snapshot.shuttle.velocity.x *= std::pow(0.9985F, delta_seconds * 60.0F);
    m_snapshot.shuttle.velocity.y *= std::pow(0.9995F, delta_seconds * 60.0F);

    m_snapshot.shuttle.position = m_snapshot.shuttle.position + m_snapshot.shuttle.velocity * delta_seconds;

    if (m_snapshot.shuttle.position.x < kShuttleRadius) {
        m_snapshot.shuttle.position.x = kShuttleRadius;
        m_snapshot.shuttle.velocity.x *= -0.65F;
    } else if (m_snapshot.shuttle.position.x > (kWorldWidth - kShuttleRadius)) {
        m_snapshot.shuttle.position.x = kWorldWidth - kShuttleRadius;
        m_snapshot.shuttle.velocity.x *= -0.65F;
    }
}

void GameModel::try_hit(PlayerState& player, const PlayerInput& current, const PlayerInput& previous)
{
    if (!current.hit || previous.hit || player.hit_cooldown > 0.0F) {
        return;
    }

    if (m_snapshot.shuttle.attached_to_player) {
        if (m_snapshot.shuttle.attached_side != player.side) {
            return;
        }

        m_snapshot.shuttle.attached_to_player = false;
        m_snapshot.shuttle.last_hitter = player.side;
        m_snapshot.shuttle.position = {
            player.position.x + (player.side == CourtSide::Left ? 56.0F : -56.0F),
            player.position.y - 92.0F
        };
        m_snapshot.shuttle.velocity = {
            player.side == CourtSide::Left ? 640.0F : -640.0F,
            player.on_ground ? -760.0F : -680.0F
        };
        player.hit_cooldown = 0.20F;
        m_snapshot.status_text = "Rally in progress.";
        return;
    }

    const Vec2 racket_center {
        player.position.x + (player.side == CourtSide::Left ? 48.0F : -48.0F),
        player.position.y - 92.0F
    };
    const Vec2 offset = m_snapshot.shuttle.position - racket_center;
    const float max_distance = 68.0F;

    if (length_squared(offset) > max_distance * max_distance) {
        return;
    }

    const float direction_x = player.side == CourtSide::Left ? 1.0F : -1.0F;
    const bool smash = !player.on_ground && m_snapshot.shuttle.position.y > (player.position.y - 118.0F);
    const float vertical_velocity = smash ? 170.0F : -720.0F;

    m_snapshot.shuttle.attached_to_player = false;
    m_snapshot.shuttle.last_hitter = player.side;
    m_snapshot.shuttle.velocity = {
        direction_x * (560.0F + std::abs(player.velocity.x) * 0.18F),
        vertical_velocity
    };
    m_snapshot.shuttle.position = racket_center;
    player.hit_cooldown = 0.24F;
    m_snapshot.status_text = smash
        ? (player.side == CourtSide::Left ? "Player 1 smashes!" : "Player 2 smashes!")
        : (player.side == CourtSide::Left ? "Player 1 returns the shuttle." : "Player 2 returns the shuttle.");
}

void GameModel::resolve_net_collision()
{
    const float net_half_width = 8.0F;
    const bool inside_net_width =
        std::abs(m_snapshot.shuttle.position.x - kNetX) <= (kShuttleRadius + net_half_width);

    if (!inside_net_width) {
        return;
    }

    if (m_snapshot.shuttle.position.y >= kNetTopY) {
        const float direction = m_snapshot.shuttle.position.x < kNetX ? -1.0F : 1.0F;
        m_snapshot.shuttle.position.x = kNetX + direction * (kShuttleRadius + net_half_width + 1.0F);
        m_snapshot.shuttle.velocity.x *= -0.45F;
        m_snapshot.status_text = "The shuttle clips the net!";
        return;
    }

    if (m_snapshot.shuttle.velocity.y > 0.0F) {
        m_snapshot.shuttle.position.y = kNetTopY - kShuttleRadius - 1.0F;
        m_snapshot.shuttle.velocity.y *= -0.35F;
        m_snapshot.status_text = "Net cord bounce!";
    }
}

void GameModel::resolve_point_if_needed()
{
    if (m_snapshot.shuttle.position.y < (kGroundY - kShuttleRadius)) {
        return;
    }

    const CourtSide serving_side = m_snapshot.shuttle.position.x < kNetX ? CourtSide::Right : CourtSide::Left;

    if (serving_side == CourtSide::Left) {
        ++m_snapshot.left_score;
    } else {
        ++m_snapshot.right_score;
    }

    const bool match_finished =
        m_snapshot.left_score >= GameSnapshot::score_limit || m_snapshot.right_score >= GameSnapshot::score_limit;

    if (match_finished) {
        m_snapshot.match_over = true;
        m_snapshot.shuttle.attached_to_player = true;
        m_snapshot.shuttle.attached_side = serving_side;
        m_snapshot.status_text = serving_side == CourtSide::Left
            ? "Player 1 wins the match! Press R to restart."
            : "Player 2 wins the match! Press R to restart.";
        attach_shuttle_to_server();
        return;
    }

    m_snapshot.status_text = serving_side == CourtSide::Left
        ? "Point for Player 1. Player 1 serves next."
        : "Point for Player 2. Player 2 serves next.";

    reset_rally(serving_side);
}

void GameModel::attach_shuttle_to_server()
{
    const PlayerState& server = player_for_side(m_snapshot.shuttle.attached_side);
    m_snapshot.shuttle.position = {
        server.position.x + (server.side == CourtSide::Left ? 46.0F : -46.0F),
        server.position.y - 108.0F
    };
    m_snapshot.shuttle.velocity = {};
}

PlayerState& GameModel::player_for_side(CourtSide side) noexcept
{
    return side == CourtSide::Left ? m_snapshot.left_player : m_snapshot.right_player;
}

const PlayerState& GameModel::player_for_side(CourtSide side) const noexcept
{
    return side == CourtSide::Left ? m_snapshot.left_player : m_snapshot.right_player;
}
