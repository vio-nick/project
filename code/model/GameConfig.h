#pragma once

namespace shooter {

struct GameConfig {
    float arenaWidth {960.0F};
    float arenaHeight {540.0F};

    float playerRadius {14.0F};
    float playerMoveSpeed {220.0F};
    float playerFireCooldown {0.18F};

    float projectileRadius {5.0F};
    float projectileSpeed {420.0F};
    float projectileLifetime {1.6F};
    int projectileDamage {1};
};

}  // namespace shooter
