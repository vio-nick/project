#pragma once

#include <algorithm>
#include <cmath>

namespace shooter {

struct Vec2 {
    float x {0.0F};
    float y {0.0F};
};

struct ObstacleRect {
    Vec2 center {};
    Vec2 halfSize {};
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

inline float dot(const Vec2& lhs, const Vec2& rhs)
{
    return lhs.x * rhs.x + lhs.y * rhs.y;
}

inline Vec2 normalized(const Vec2& value)
{
    const float magnitude = length(value);
    if (magnitude <= 0.0001F) {
        return {};
    }

    return {value.x / magnitude, value.y / magnitude};
}

inline float distanceSquared(const Vec2& lhs, const Vec2& rhs)
{
    return lengthSquared(lhs - rhs);
}

inline float distance(const Vec2& lhs, const Vec2& rhs)
{
    return std::sqrt(distanceSquared(lhs, rhs));
}

inline Vec2 clampToArena(const Vec2& position, float radius, float width, float height)
{
    return {
        std::clamp(position.x, radius, width - radius),
        std::clamp(position.y, radius, height - radius),
    };
}

enum class PlayerId {
    one = 0,
    two = 1,
};

enum class GamePhase {
    playing,
    paused,
    boss,
    finale,
    victory,
    defeat,
};

enum class PlayerRole {
    support,
    survivor,
    finalBoss,
};

enum class EnemyKind {
    warrior,
    archer,
    mage,
    boss,
};

enum class PickupKind {
    experience,
};

enum class ProjectileEffectKind {
    none,
    archerShot,
    mageSlow,
    mageWeaken,
    mageSilence,
    bossBurst,
};

enum class ImpactEffectKind {
    bossMelee,
    bossBurst,
    bossShield,
    bossEntrance,
    bossStomp,
    warriorMelee,
    archerHit,
    mageSlow,
    mageWeaken,
    mageSilence,
};

struct PlayerInput {
    float moveX {0.0F};
    float moveY {0.0F};
    bool firing {false};
    Vec2 aimDirection {1.0F, 0.0F};
    bool primarySkill {false};
    bool secondarySkill {false};
    bool tertiarySkill {false};
};

}  // namespace shooter
