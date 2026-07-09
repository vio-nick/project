#pragma once

namespace shooter {

struct GameConfig {
    float arenaWidth {640.0F};
    float arenaHeight {360.0F};

    bool enableSecondPlayer {false};

    float playerRadius {12.0F};
    int playerMaxHealth {10};
    float playerMoveSpeed {180.0F};
    float playerFireCooldown {0.35F};
    float playerInvulnerabilitySeconds {0.5F};

    float projectileRadius {4.0F};
    float projectileSpeed {320.0F};
    float projectileLifetime {2.2F};
    int projectileDamage {1};

    float enemyRadius {11.0F};
    int enemyHealth {2};
    int enemyContactDamage {1};
    float enemyMoveSpeed {70.0F};

    float bossRadius {18.0F};
    int bossHealth {30};
    int bossContactDamage {2};
    float bossMoveSpeed {55.0F};
    float bossProjectileRadius {6.0F};
    int bossProjectileDamage {2};
    float bossProjectileSpeed {210.0F};
    float bossProjectileLifetime {3.0F};
    float bossProjectileCooldown {1.6F};
    float bossRangedAttackDistance {120.0F};
    int bossBurstProjectileCount {3};
    float bossBurstSpreadRadians {0.28F};
    float bossSummonInterval {5.0F};
    int bossSummonMinCount {2};
    int bossSummonMaxCount {3};
    float bossEnragedDamageMultiplier {1.5F};
    float bossEnragedSpeedMultiplier {2.0F};
    float bossEnragedSizeMultiplier {2.0F};

    float pickupRadius {8.0F};
    int experiencePickupValue {3};
    int experiencePerLevel {3};

    float spawnIntervalBase {1.35F};
    float spawnIntervalFloor {0.45F};
    float spawnDifficultyRamp {0.03F};
    float survivalDuration {18.0F};
    float pvpDuration {8.0F};
};

}  // namespace shooter
