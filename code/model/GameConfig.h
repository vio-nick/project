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
};

}  // namespace shooter
