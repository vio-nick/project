#pragma once

struct Vec2
{
    float x {};
    float y {};
};

inline Vec2 operator+(Vec2 lhs, Vec2 rhs) noexcept
{
    return { lhs.x + rhs.x, lhs.y + rhs.y };
}

inline Vec2 operator-(Vec2 lhs, Vec2 rhs) noexcept
{
    return { lhs.x - rhs.x, lhs.y - rhs.y };
}

inline Vec2 operator*(Vec2 lhs, float scalar) noexcept
{
    return { lhs.x * scalar, lhs.y * scalar };
}
