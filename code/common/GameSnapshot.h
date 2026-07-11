#pragma once

#include <vector>

#include "common/Types.h"

namespace shooter {

struct PlayerSnapshot {
    PlayerId id {PlayerId::two};
    Vec2 position {};
    Vec2 aimDirection {1.0F, 0.0F};
    float radius {12.0F};
    bool alive {true};
};

struct ProjectileSnapshot {
    int id {0};
    PlayerId owner {PlayerId::two};
    Vec2 position {};
    Vec2 velocity {};
    float radius {4.0F};
    int damage {1};
};

struct HudSnapshot {
    GamePhase phase {GamePhase::playing};
    float elapsedSeconds {0.0F};
    int projectileCount {0};
};

struct GameSnapshot {
    std::vector<PlayerSnapshot> players {};
    std::vector<ProjectileSnapshot> projectiles {};
    HudSnapshot hud {};
};

}  // namespace shooter
