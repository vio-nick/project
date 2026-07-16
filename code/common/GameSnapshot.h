#pragma once

#include <vector>

#include "common/Types.h"

namespace shooter {

struct PlayerSnapshot {
    PlayerId id {PlayerId::two};
    Vec2 position {};
    Vec2 aimDirection {1.0F, 0.0F};
    float radius {12.0F};
    int health {1};
    int maxHealth {1};
    bool alive {true};
    PlayerForm form {PlayerForm::survivor};
    bool isCharging {false};
    int level {1};
    int experience {0};
    int experienceToNextLevel {0};
    int projectileDamage {1};
    float fireCooldown {0.0F};
    float moveSpeed {0.0F};
    UpgradeType lastUpgrade {UpgradeType::none};
    float bossFanCooldownRemaining {0.0F};
    float bossDashCooldownRemaining {0.0F};
    float bossSummonCooldownRemaining {0.0F};
};

struct EnemySnapshot {
    int id {0};
    EnemyType type {EnemyType::chaser};
    Vec2 position {};
    float radius {12.0F};
    int health {1};
    int maxHealth {1};
    bool isCharging {false};
    bool isSummoned {false};
};

struct ProjectileSnapshot {
    int id {0};
    ProjectileFaction faction {ProjectileFaction::player};
    Vec2 position {};
    Vec2 velocity {};
    float radius {4.0F};
    int damage {1};
};

struct ExperienceOrbSnapshot {
    int id {0};
    Vec2 position {};
    float radius {7.0F};
    int experience {1};
};

struct ObstacleSnapshot {
    int id {0};
    Rect bounds {};
    int health {1};
    int maxHealth {1};
};

struct HudSnapshot {
    GamePhase phase {GamePhase::playing};
    float elapsedSeconds {0.0F};
    int projectileCount {0};
    int enemyCount {0};
    int defeatedEnemyCount {0};
    int playerHealth {1};
    int playerMaxHealth {1};
    int finalDialogueLine {0};
    int finalDialogueLineCount {0};
};

struct GameSnapshot {
    std::vector<PlayerSnapshot> players {};
    std::vector<EnemySnapshot> enemies {};
    std::vector<ProjectileSnapshot> projectiles {};
    std::vector<ExperienceOrbSnapshot> experienceOrbs {};
    std::vector<ObstacleSnapshot> obstacles {};
    HudSnapshot hud {};
};

}  // namespace shooter
