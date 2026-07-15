#pragma once

#include <cstdint>
#include <optional>

namespace shooter {

struct GameConfig {
    float arenaWidth {960.0F};
    float arenaHeight {540.0F};

    float playerRadius {14.0F};
    int playerMaxHealth {12};
    float playerMoveSpeed {220.0F};
    float playerFireCooldown {0.18F};
    float playerOneAutoFireCooldown {0.32F};

    float projectileRadius {5.0F};
    float projectileSpeed {420.0F};
    float projectileLifetime {1.6F};
    int projectileDamage {1};

    float experienceOrbRadius {7.0F};
    std::optional<std::uint32_t> upgradeRandomSeed {};

    int obstacleMaxHealth {12};
    int bossDashObstacleDamage {5};

    float enemyRadius {13.0F};
    int chaserHealth {3};
    int rangedHealth {2};
    float chaserMoveSpeed {95.0F};
    float rangedMoveSpeed {62.0F};
    int contactDamage {1};
    float enemyContactCooldown {0.7F};
    float rangedFireCooldown {1.3F};
    float rangedProjectileSpeed {245.0F};
    float rangedProjectileLifetime {2.8F};
    float initialEnemySpawnDelay {0.8F};
    float minimumEnemySpawnInterval {0.35F};
    float enemySpawnIntervalReductionPerSecond {0.012F};
    bool randomEnemySpawnPositions {true};
    std::optional<std::uint32_t> enemySpawnRandomSeed {};

    float bossAppearSeconds {45.0F};
    float bossRadius {28.0F};
    int bossHealth {40};
    float bossMoveSpeed {78.0F};
    int bossContactDamage {2};
    int bossProjectileDamage {2};
    float bossFireCooldown {0.8F};
    float bossProjectileSpeed {285.0F};
    float bossBurstCooldown {2.2F};
    int bossBurstProjectileCount {3};
    float bossBurstSpreadRadians {0.28F};
    float bossChargeCooldown {3.5F};
    float bossChargeDuration {0.55F};
    float bossChargeSpeedMultiplier {3.0F};

    float finalBossRadius {26.0F};
    int finalBossMaxHealth {32};
    float finalBossMoveSpeed {250.0F};
    int finalBossContactDamage {2};
    float finalBossContactCooldown {0.7F};
    float finalBossFanCooldown {1.2F};
    int finalBossFanProjectileCount {5};
    float finalBossFanSpreadRadians {0.22F};
    int finalBossFanProjectileDamage {2};
    float finalBossFanProjectileSpeed {320.0F};
    float finalBossDashCooldown {3.0F};
    float finalBossDashDuration {0.27F};
    float finalBossDashSpeedMultiplier {3.0F};
    float finalBossSummonCooldown {5.0F};
    int finalBossSummonCount {2};
    int finalBossMinionHealth {2};
    float finalBossMinionMoveSpeed {95.0F};
    int finalBossMinionContactDamage {1};
};

}  // namespace shooter
