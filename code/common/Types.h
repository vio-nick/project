#pragma once

#include <cmath>

namespace shooter {

struct Vec2 {
    float x {0.0F};
    float y {0.0F};
};

struct Rect {
    float x {0.0F};
    float y {0.0F};
    float width {0.0F};
    float height {0.0F};
};

inline Vec2 operator+(const Vec2& lhs, const Vec2& rhs)
{
    return {lhs.x + rhs.x, lhs.y + rhs.y};
}

inline Vec2 operator-(const Vec2& lhs, const Vec2& rhs)
{
    return {lhs.x - rhs.x, lhs.y - rhs.y};
}

inline Vec2 operator*(const Vec2& value, float scalar)
{
    return {value.x * scalar, value.y * scalar};
}

inline Vec2& operator+=(Vec2& lhs, const Vec2& rhs)
{
    lhs.x += rhs.x;
    lhs.y += rhs.y;
    return lhs;
}

inline float lengthSquared(const Vec2& value)
{
    return value.x * value.x + value.y * value.y;
}

inline float length(const Vec2& value)
{
    return std::sqrt(lengthSquared(value));
}

inline Vec2 normalized(const Vec2& value)
{
    const float magnitude = length(value);
    if (magnitude <= 0.0001F) {
        return {};
    }

    return {value.x / magnitude, value.y / magnitude};
}

enum class PlayerId {
    one = 0,
    two = 1,
};

enum class GamePhase {
    playing,
    bossFight,
    finalDialogue,
    finalBattle,
    paused,
    defeated,
    victory,
};

enum class GameStage {
    survival,
    boss,
    pvp,
};

enum class PlayerForm {
    support,
    survivor,
    finalBoss,
};

enum class BossAbility {
    fanBurst,
    dash,
    summon,
};

enum class EnemyType {
    chaser,
    ranged,
    boss,
};

enum class ProjectileFaction {
    player,
    enemy,
};

enum class UpgradeType {
    none,
    damage,
    fireRate,
    moveSpeed,
};

struct PlayerInput {
    float moveX {0.0F};
    float moveY {0.0F};
    bool firing {false};
    Vec2 aimDirection {1.0F, 0.0F};
};

}  // namespace shooter
