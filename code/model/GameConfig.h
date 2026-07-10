#pragma once

namespace shooter {

struct GameConfig {
    float arenaWidth {640.0F};
    float arenaHeight {360.0F};
    bool enableDefaultObstacleLayout {true};
    float obstacleLayoutMinWidth {520.0F};
    float obstacleLayoutMinHeight {300.0F};
    int obstacleMaxHealth {12};
    int projectileObstacleDamage {1};
    int bossChargeObstacleDamage {4};

    bool enableSecondPlayer {false};

    float playerRadius {12.0F};
    int playerMaxHealth {10};
    float playerMoveSpeed {180.0F};
    float playerFireCooldown {0.35F};
    float supportAutoFireCooldown {0.45F};
    float playerInvulnerabilitySeconds {0.5F};

    float projectileRadius {4.0F};
    float projectileSpeed {320.0F};
    float projectileLifetime {2.2F};
    int projectileDamage {1};

    float enemyRadius {11.0F};
    int enemyHealth {2};
    int enemyContactDamage {1};
    float enemyMoveSpeed {70.0F};
    float warriorMoveSpeed {76.0F};
    int warriorHealth {3};
    int warriorContactDamage {2};
    float archerMoveSpeed {66.0F};
    int archerHealth {2};
    float archerAttackRange {320.0F};
    float archerProjectileRadius {5.0F};
    int archerProjectileDamage {1};
    float archerProjectileSpeed {230.0F};
    float archerProjectileLifetime {2.6F};
    float archerProjectileCooldown {0.9F};
    float mageMoveSpeed {62.0F};
    int mageHealth {2};
    float mageAttackRange {340.0F};
    float mageProjectileRadius {5.5F};
    int mageProjectileDamage {1};
    float mageProjectileSpeed {210.0F};
    float mageProjectileLifetime {2.8F};
    float mageProjectileCooldown {1.1F};
    float slowDuration {2.5F};
    float slowMoveMultiplier {0.55F};
    float weakenDuration {3.0F};
    float weakenDamageMultiplier {0.6F};
    float silenceDuration {1.8F};

    float bossRadius {18.0F};
    int bossHealth {90};
    int bossHealthPerAverageLevel {18};
    int bossContactDamage {2};
    float bossMoveSpeed {55.0F};
    float bossIntroInvulnerability {1.0F};
    float bossProjectileRadius {6.0F};
    int bossProjectileDamage {2};
    float bossProjectileSpeed {210.0F};
    float bossProjectileLifetime {3.0F};
    float bossProjectileCooldown {1.6F};
    int bossEntranceProjectileCount {12};
    float bossRangedAttackDistance {120.0F};
    int bossBurstProjectileCount {3};
    float bossBurstSpreadRadians {0.28F};
    float bossSummonInterval {3.0F};
    int bossSummonMinCount {3};
    int bossSummonMaxCount {4};
    float bossShieldBlockEffectDuration {0.18F};
    float bossChargeCooldown {2.8F};
    float bossChargeSpeed {250.0F};
    float bossChargeDuration {0.55F};
    float bossChargeMinDistance {90.0F};
    float bossBlindChargeChance {0.45F};
    float bossBlindChargeDelay {0.6F};
    float bossStompCooldown {2.1F};
    float bossStompTriggerDistance {82.0F};
    float bossStompRadius {72.0F};
    int bossStompDamage {3};
    float bossEnragedDamageMultiplier {1.5F};
    float bossEnragedSpeedMultiplier {2.0F};
    float bossEnragedSizeMultiplier {2.0F};

    float pickupRadius {8.0F};
    int experiencePickupValue {3};
    int experiencePerLevel {3};

    float spawnIntervalBase {1.35F};
    float spawnIntervalFloor {0.45F};
    float spawnDifficultyRamp {0.03F};
    float spawnIntervalJitterRatio {0.3F};
    bool randomizeEnemySpawnPosition {true};
    float survivalDuration {18.0F};
    float bossSpawnDelayJitter {1.0F};
    bool randomizeBossSpawnPosition {true};

    float finalBossRadius {26.0F};
    int finalBossHealth {65};
    float finalBossMoveSpeed {150.0F};
    int finalBossContactDamage {3};
    float finalBossInvulnerabilitySeconds {0.4F};
    float finalBossBarrageCooldown {1.25F};
    int finalBossBarrageProjectileCount {7};
    float finalBossBarrageSpreadRadians {0.18F};
    int finalBossProjectileDamage {2};
    float finalBossProjectileSpeed {280.0F};
    float finalBossProjectileLifetime {3.2F};
    float finalBossMeteorCooldown {3.5F};
    int finalBossMeteorCount {5};
    int finalBossMeteorDamage {2};
    float finalBossMeteorRadius {7.0F};
    float finalBossMeteorSpeed {220.0F};
    float finalBossSummonCooldown {5.5F};
    int finalBossSummonMinCount {2};
    int finalBossSummonMaxCount {3};
};

}  // namespace shooter
