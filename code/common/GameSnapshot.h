#pragma once

#include <optional>
#include <vector>

#include "common/Types.h"

namespace shooter {

struct PlayerSnapshot {
    PlayerId id {PlayerId::one};
    PlayerRole role {PlayerRole::support};
    Vec2 position {};
    Vec2 aimDirection {1.0F, 0.0F};
    float radius {12.0F};
    int health {10};
    int maxHealth {10};
    int level {1};
    int experience {0};
    int experienceToNextLevel {3};
    bool autoAim {false};
    float slowRemaining {0.0F};
    float weakenRemaining {0.0F};
    float silenceRemaining {0.0F};
    float damageMultiplier {1.0F};
    bool alive {true};
};

struct EnemySnapshot {
    int id {0};
    EnemyKind kind {EnemyKind::warrior};
    Vec2 position {};
    float radius {10.0F};
    int health {2};
    int maxHealth {2};
    bool invulnerable {false};
    bool shielded {false};
    bool charging {false};
    bool alive {true};
};

struct ProjectileSnapshot {
    int id {0};
    PlayerId owner {PlayerId::one};
    bool hostileToPlayers {false};
    EnemyKind sourceKind {EnemyKind::warrior};
    ProjectileEffectKind effectKind {ProjectileEffectKind::none};
    Vec2 position {};
    Vec2 velocity {};
    float radius {4.0F};
    int damage {1};
};

struct ObstacleSnapshot {
    int id {0};
    Vec2 center {};
    Vec2 halfSize {};
    int health {0};
    int maxHealth {0};
};

struct ImpactEffectSnapshot {
    ImpactEffectKind kind {ImpactEffectKind::warriorMelee};
    Vec2 position {};
    float radius {12.0F};
    float remainingSeconds {0.0F};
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
    std::vector<ObstacleSnapshot> obstacles {};
    std::vector<PickupSnapshot> pickups {};
    std::vector<ImpactEffectSnapshot> effects {};
    HudSnapshot hud {};
};

}  // namespace shooter
