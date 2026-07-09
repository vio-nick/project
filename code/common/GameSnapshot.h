#pragma once

#include <optional>
#include <vector>

#include "common/Types.h"

namespace shooter {

struct PlayerSnapshot {
    PlayerId id {PlayerId::one};
    Vec2 position {};
    float radius {12.0F};
    int health {10};
    int maxHealth {10};
    int level {1};
    int experience {0};
    int experienceToNextLevel {3};
    bool alive {true};
};

struct EnemySnapshot {
    int id {0};
    EnemyKind kind {EnemyKind::grunt};
    Vec2 position {};
    float radius {10.0F};
    int health {2};
    int maxHealth {2};
    bool alive {true};
};

struct ProjectileSnapshot {
    int id {0};
    PlayerId owner {PlayerId::one};
    bool hostileToPlayers {false};
    Vec2 position {};
    Vec2 velocity {};
    float radius {4.0F};
    int damage {1};
};

struct PickupSnapshot {
    int id {0};
    PickupKind kind {PickupKind::experience};
    Vec2 position {};
    float radius {8.0F};
    int amount {0};
};

struct HudSnapshot {
    GamePhase phase {GamePhase::playing};
    float elapsedSeconds {0.0F};
    float phaseSecondsRemaining {0.0F};
    int aliveEnemyCount {0};
    bool bossActive {false};
    std::optional<PlayerId> winner {};
};

struct GameSnapshot {
    std::vector<PlayerSnapshot> players {};
    std::vector<EnemySnapshot> enemies {};
    std::vector<ProjectileSnapshot> projectiles {};
    std::vector<PickupSnapshot> pickups {};
    HudSnapshot hud {};
};

}  // namespace shooter
