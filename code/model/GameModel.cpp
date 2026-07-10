#include "model/GameModel.h"

#include <algorithm>
#include <cmath>

namespace shooter {

namespace {

constexpr float kEpsilon = 0.0001F;

std::size_t indexForPlayer(PlayerId id)
{
    return id == PlayerId::one ? 0U : 1U;
}

bool overlaps(const Vec2& lhs, float lhsRadius, const Vec2& rhs, float rhsRadius)
{
    const float radiusSum = lhsRadius + rhsRadius;
    return distanceSquared(lhs, rhs) <= radiusSum * radiusSum;
}

Vec2 closestPointInRect(const Vec2& point, const ObstacleRect& rect)
{
    return {
        std::clamp(point.x, rect.center.x - rect.halfSize.x, rect.center.x + rect.halfSize.x),
        std::clamp(point.y, rect.center.y - rect.halfSize.y, rect.center.y + rect.halfSize.y),
    };
}

bool overlapsRect(const Vec2& center, float radius, const ObstacleRect& rect)
{
    const Vec2 closest = closestPointInRect(center, rect);
    return distanceSquared(center, closest) <= radius * radius;
}

bool lineIntersectsExpandedRect(const Vec2& start, const Vec2& end, const ObstacleRect& rect, float padding)
{
    const float minX = rect.center.x - rect.halfSize.x - padding;
    const float maxX = rect.center.x + rect.halfSize.x + padding;
    const float minY = rect.center.y - rect.halfSize.y - padding;
    const float maxY = rect.center.y + rect.halfSize.y + padding;
    const Vec2 delta = end - start;

    float tMin = 0.0F;
    float tMax = 1.0F;

    const auto clipAxis = [&](float startValue, float deltaValue, float axisMin, float axisMax) {
        if (std::abs(deltaValue) <= kEpsilon) {
            return startValue >= axisMin && startValue <= axisMax;
        }

        float t1 = (axisMin - startValue) / deltaValue;
        float t2 = (axisMax - startValue) / deltaValue;
        if (t1 > t2) {
            std::swap(t1, t2);
        }

        tMin = std::max(tMin, t1);
        tMax = std::min(tMax, t2);
        return tMin <= tMax;
    };

    return clipAxis(start.x, delta.x, minX, maxX) && clipAxis(start.y, delta.y, minY, maxY);
}

Vec2 rotateVector(const Vec2& value, float radians)
{
    const float cosValue = std::cos(radians);
    const float sinValue = std::sin(radians);
    return {
        value.x * cosValue - value.y * sinValue,
        value.x * sinValue + value.y * cosValue,
    };
}

float crossZ(const Vec2& lhs, const Vec2& rhs)
{
    return lhs.x * rhs.y - lhs.y * rhs.x;
}

}  // namespace

GameModel::GameModel()
    : GameModel(GameConfig {})
{
}

GameModel::GameModel(GameConfig config)
    : config_(config)
{
    restart();
}

void GameModel::restart()
{
    phase_ = GamePhase::playing;
    elapsedSeconds_ = 0.0F;
    spawnTimerSeconds_ = 0.0F;
    bossSpawnTriggerSeconds_ = 0.0F;
    bossSpawned_ = false;
    nextEnemyId_ = 1;
    nextProjectileId_ = 1;
    nextPickupId_ = 1;
    nextObstacleId_ = 1;
    winner_.reset();
    inputs_.fill(PlayerInput {});
    random_.seed(std::random_device {}());
    enemies_.clear();
    projectiles_.clear();
    obstacles_.clear();
    pickups_.clear();
    effects_.clear();
    players_.clear();
    initializeDefaultObstacles();

    players_.push_back(Player {
        .id = PlayerId::one,
        .role = PlayerRole::support,
        .position = resolveObstacleCollisions({config_.arenaWidth * 0.25F, config_.arenaHeight * 0.5F}, config_.playerRadius),
        .health = config_.playerMaxHealth,
        .maxHealth = config_.playerMaxHealth,
        .radius = config_.playerRadius,
        .moveSpeed = config_.playerMoveSpeed,
        .autoAim = true,
        .canLevel = true,
    });

    if (config_.enableSecondPlayer) {
        players_.push_back(Player {
            .id = PlayerId::two,
            .role = PlayerRole::survivor,
            .position = resolveObstacleCollisions({config_.arenaWidth * 0.75F, config_.arenaHeight * 0.5F}, config_.playerRadius),
            .health = config_.playerMaxHealth,
            .maxHealth = config_.playerMaxHealth,
            .radius = config_.playerRadius,
            .moveSpeed = config_.playerMoveSpeed,
        });
    } else {
        players_.front().role = PlayerRole::survivor;
        players_.front().autoAim = true;
        players_.front().canLevel = true;
    }

    spawnTimerSeconds_ = nextSpawnInterval();
    bossSpawnTriggerSeconds_ = nextBossSpawnTriggerTime();
    syncSnapshot();
}

void GameModel::tick(float deltaSeconds)
{
    if (deltaSeconds <= 0.0F || phase_ == GamePhase::paused || phase_ == GamePhase::victory || phase_ == GamePhase::defeat) {
        syncSnapshot();
        return;
    }

    elapsedSeconds_ += deltaSeconds;

    for (Player& player : players_) {
        player.fireCooldownRemaining = std::max(0.0F, player.fireCooldownRemaining - deltaSeconds);
        player.invulnerabilityRemaining = std::max(0.0F, player.invulnerabilityRemaining - deltaSeconds);
        player.slowRemaining = std::max(0.0F, player.slowRemaining - deltaSeconds);
        player.weakenRemaining = std::max(0.0F, player.weakenRemaining - deltaSeconds);
        player.silenceRemaining = std::max(0.0F, player.silenceRemaining - deltaSeconds);
    }

    if (phase_ == GamePhase::playing) {
        trySpawnEnemyWave(deltaSeconds);
        tryEnterBossPhase();
    }

    updatePlayers(deltaSeconds);
    updateEnemies(deltaSeconds);
    updateProjectiles(deltaSeconds);
    processProjectileHits();
    processEnemyContacts();
    processFinaleContacts();
    updateBossShieldState();
    updatePickups();
    updateEffects(deltaSeconds);
    removeDeadEntities();

    const Player* survivor = findSurvivorPlayer();
    if (survivor != nullptr && !survivor->alive) {
        phase_ = GamePhase::defeat;
        winner_.reset();
    } else {
        const bool anyPlayerAlive = std::any_of(players_.begin(), players_.end(), [](const Player& player) { return player.alive; });
        if (!anyPlayerAlive) {
            phase_ = GamePhase::defeat;
            winner_.reset();
        }
    }

    if (phase_ == GamePhase::finale) {
        const Player* bossPlayer = findFinalBossPlayer();
        if (bossPlayer != nullptr && !bossPlayer->alive) {
            phase_ = GamePhase::victory;
            winner_ = PlayerId::two;
        }
    }

    if (phase_ == GamePhase::victory) {
        if (!winner_.has_value()) {
            if (const Player* finalSurvivor = findSurvivorPlayer(); finalSurvivor != nullptr && finalSurvivor->alive) {
                winner_ = finalSurvivor->id;
            } else {
                winner_ = PlayerId::one;
            }
        }
    }

    if (phase_ == GamePhase::defeat) {
        phase_ = GamePhase::defeat;
        winner_.reset();
    }

    syncSnapshot();
}

void GameModel::setPlayerInput(PlayerId id, const PlayerInput& input)
{
    inputs_[indexForPlayer(id)] = input;
}

const GameConfig& GameModel::config() const
{
    return config_;
}

GamePhase GameModel::phase() const
{
    return phase_;
}

const GameSnapshot& GameModel::snapshot() const
{
    return snapshot_;
}

void GameModel::setPlayerPosition(PlayerId id, Vec2 position)
{
    if (Player* player = findPlayer(id)) {
        player->position = resolveObstacleCollisions(position, player->radius);
        syncSnapshot();
    }
}

void GameModel::setPlayerHealth(PlayerId id, int health)
{
    if (Player* player = findPlayer(id)) {
        player->health = std::clamp(health, 0, player->maxHealth);
        player->alive = player->health > 0;
        syncSnapshot();
    }
}

void GameModel::spawnEnemy(Vec2 position, EnemyKind kind)
{
    enemies_.push_back(buildEnemy(position, kind));

    if (kind == EnemyKind::boss) {
        bossSpawned_ = true;
        phase_ = GamePhase::boss;
    }

    syncSnapshot();
}

GameModel::Enemy GameModel::buildEnemy(Vec2 position, EnemyKind kind)
{
    Enemy enemy {};
    enemy.id = nextEnemyId_++;
    enemy.kind = kind;
    switch (kind) {
    case EnemyKind::warrior:
        enemy.radius = config_.enemyRadius;
        enemy.maxHealth = config_.warriorHealth;
        enemy.contactDamage = config_.warriorContactDamage;
        enemy.moveSpeed = config_.warriorMoveSpeed;
        enemy.attackRange = 0.0F;
        break;
    case EnemyKind::archer:
        enemy.radius = config_.enemyRadius;
        enemy.maxHealth = config_.archerHealth;
        enemy.contactDamage = config_.enemyContactDamage;
        enemy.moveSpeed = config_.archerMoveSpeed;
        enemy.attackRange = config_.archerAttackRange;
        enemy.projectileCooldownRemaining = 0.0F;
        break;
    case EnemyKind::mage:
        enemy.radius = config_.enemyRadius;
        enemy.maxHealth = config_.mageHealth;
        enemy.contactDamage = config_.enemyContactDamage;
        enemy.moveSpeed = config_.mageMoveSpeed;
        enemy.attackRange = config_.mageAttackRange;
        enemy.projectileCooldownRemaining = 0.0F;
        break;
    case EnemyKind::boss:
        enemy.radius = config_.bossRadius;
        enemy.maxHealth = config_.bossHealth + std::max(0, averagePlayerLevel() - 1) * config_.bossHealthPerAverageLevel;
        enemy.contactDamage = config_.bossContactDamage;
        enemy.moveSpeed = config_.bossMoveSpeed;
        enemy.attackRange = config_.bossRangedAttackDistance;
        enemy.invulnerabilityRemaining = config_.bossIntroInvulnerability;
        enemy.projectileCooldownRemaining = 0.0F;
        enemy.summonCooldownRemaining = config_.bossSummonInterval;
        enemy.chargeCooldownRemaining = config_.bossChargeCooldown * 0.45F;
        enemy.stompCooldownRemaining = config_.bossStompCooldown * 0.5F;
        enemy.entranceBurstPending = true;
        break;
    }

    enemy.position = resolveObstacleCollisions(position, enemy.radius);
    enemy.health = enemy.maxHealth;
    enemy.trackedTargetPosition = enemy.position;
    enemy.navigationBias = enemy.id % 2 == 0 ? 1.0F : -1.0F;
    return enemy;
}

EnemyKind GameModel::randomSpecialEnemyKind()
{
    switch ((nextEnemyId_ - 1) % 3) {
    case 0:
        return EnemyKind::warrior;
    case 1:
        return EnemyKind::archer;
    default:
        return EnemyKind::mage;
    }
}

int GameModel::averagePlayerLevel() const
{
    int totalLevel = 0;
    int playerCount = 0;

    for (const Player& player : players_) {
        if (!player.alive) {
            continue;
        }

        totalLevel += player.level;
        ++playerCount;
    }

    if (playerCount == 0) {
        return 1;
    }

    return std::max(1, static_cast<int>(std::round(static_cast<float>(totalLevel) / static_cast<float>(playerCount))));
}

void GameModel::clearEnemies()
{
    enemies_.clear();
    effects_.clear();
    syncSnapshot();
}

void GameModel::initializeDefaultObstacles()
{
    if (!config_.enableDefaultObstacleLayout
        || config_.arenaWidth < config_.obstacleLayoutMinWidth
        || config_.arenaHeight < config_.obstacleLayoutMinHeight) {
        return;
    }

    const auto addObstacle = [this](Vec2 center, Vec2 halfSize) {
        obstacles_.push_back(Obstacle {
            .id = nextObstacleId_++,
            .bounds = ObstacleRect {.center = center, .halfSize = halfSize},
            .health = config_.obstacleMaxHealth,
            .maxHealth = config_.obstacleMaxHealth,
        });
    };

    const Vec2 obstacleHalfSize {config_.arenaWidth * 0.05F, config_.arenaHeight * 0.09F};
    addObstacle({config_.arenaWidth * 0.22F, config_.arenaHeight * 0.22F}, obstacleHalfSize);
    addObstacle({config_.arenaWidth * 0.78F, config_.arenaHeight * 0.22F}, obstacleHalfSize);
    addObstacle({config_.arenaWidth * 0.22F, config_.arenaHeight * 0.78F}, obstacleHalfSize);
    addObstacle({config_.arenaWidth * 0.78F, config_.arenaHeight * 0.78F}, obstacleHalfSize);
}

Vec2 GameModel::resolveObstacleCollisions(Vec2 position, float radius) const
{
    position = clampToArena(position, radius, config_.arenaWidth, config_.arenaHeight);

    for (int iteration = 0; iteration < 4; ++iteration) {
        bool moved = false;

        for (const Obstacle& obstacle : obstacles_) {
            if (!obstacle.alive) {
                continue;
            }

            if (!overlapsRect(position, radius, obstacle.bounds)) {
                continue;
            }

            const float left = obstacle.bounds.center.x - obstacle.bounds.halfSize.x;
            const float right = obstacle.bounds.center.x + obstacle.bounds.halfSize.x;
            const float top = obstacle.bounds.center.y - obstacle.bounds.halfSize.y;
            const float bottom = obstacle.bounds.center.y + obstacle.bounds.halfSize.y;
            const Vec2 closest = closestPointInRect(position, obstacle.bounds);
            Vec2 push = position - closest;
            const float pushLength = length(push);

            if (pushLength > kEpsilon) {
                position += push * ((radius - pushLength + 0.05F) / pushLength);
            } else {
                const float escapeLeft = std::abs(position.x - left);
                const float escapeRight = std::abs(right - position.x);
                const float escapeTop = std::abs(position.y - top);
                const float escapeBottom = std::abs(bottom - position.y);
                const float minimumEscape = std::min(std::min(escapeLeft, escapeRight), std::min(escapeTop, escapeBottom));

                if (minimumEscape == escapeLeft) {
                    position.x = left - radius - 0.05F;
                } else if (minimumEscape == escapeRight) {
                    position.x = right + radius + 0.05F;
                } else if (minimumEscape == escapeTop) {
                    position.y = top - radius - 0.05F;
                } else {
                    position.y = bottom + radius + 0.05F;
                }
            }

            position = clampToArena(position, radius, config_.arenaWidth, config_.arenaHeight);
            moved = true;
        }

        if (!moved) {
            break;
        }
    }

    return position;
}

Vec2 GameModel::moveWithObstacleCollisions(Vec2 position, Vec2 delta, float radius) const
{
    const float distanceToTravel = std::max(std::abs(delta.x), std::abs(delta.y));
    const int stepCount = std::max(1, static_cast<int>(std::ceil(distanceToTravel / std::max(4.0F, radius * 0.45F))));
    const float inverseStepCount = 1.0F / static_cast<float>(stepCount);
    const Vec2 stepDelta = delta * inverseStepCount;

    for (int step = 0; step < stepCount; ++step) {
        position = resolveObstacleCollisions({position.x + stepDelta.x, position.y}, radius);
        position = resolveObstacleCollisions({position.x, position.y + stepDelta.y}, radius);
    }

    return position;
}

bool GameModel::overlapsAnyObstacle(const Vec2& position, float radius) const
{
    return std::any_of(obstacles_.begin(), obstacles_.end(), [&](const Obstacle& obstacle) {
        return obstacle.alive && overlapsRect(position, radius, obstacle.bounds);
    });
}

GameModel::Player* GameModel::findPlayer(PlayerId id)
{
    auto it = std::find_if(players_.begin(), players_.end(), [id](const Player& player) { return player.id == id; });
    return it == players_.end() ? nullptr : &(*it);
}

const GameModel::Player* GameModel::findPlayer(PlayerId id) const
{
    auto it = std::find_if(players_.begin(), players_.end(), [id](const Player& player) { return player.id == id; });
    return it == players_.end() ? nullptr : &(*it);
}

GameModel::Player* GameModel::findFinalBossPlayer()
{
    auto it = std::find_if(players_.begin(), players_.end(), [](const Player& player) {
        return player.role == PlayerRole::finalBoss;
    });
    return it == players_.end() ? nullptr : &(*it);
}

const GameModel::Player* GameModel::findFinalBossPlayer() const
{
    auto it = std::find_if(players_.begin(), players_.end(), [](const Player& player) {
        return player.role == PlayerRole::finalBoss;
    });
    return it == players_.end() ? nullptr : &(*it);
}

GameModel::Player* GameModel::findSurvivorPlayer()
{
    auto it = std::find_if(players_.begin(), players_.end(), [](const Player& player) {
        return player.role == PlayerRole::survivor;
    });
    return it == players_.end() ? nullptr : &(*it);
}

const GameModel::Player* GameModel::findSurvivorPlayer() const
{
    auto it = std::find_if(players_.begin(), players_.end(), [](const Player& player) {
        return player.role == PlayerRole::survivor;
    });
    return it == players_.end() ? nullptr : &(*it);
}

const GameModel::Enemy* GameModel::findNearestEnemy(const Vec2& origin) const
{
    const Enemy* bestEnemy = nullptr;

    const auto findBestMatch = [&](bool allowProtectedBoss) {
        const Enemy* candidateEnemy = nullptr;
        float candidateDistance = 0.0F;

        for (const Enemy& enemy : enemies_) {
            if (!enemy.alive) {
                continue;
            }

            const bool protectedBoss = enemy.kind == EnemyKind::boss && (enemy.invulnerabilityRemaining > 0.0F || enemy.summonShieldActive);
            if (!allowProtectedBoss && protectedBoss) {
                continue;
            }

            const float distanceToEnemy = distanceSquared(origin, enemy.position);
            if (candidateEnemy == nullptr || distanceToEnemy < candidateDistance) {
                candidateEnemy = &enemy;
                candidateDistance = distanceToEnemy;
            }
        }

        return candidateEnemy;
    };

    bestEnemy = findBestMatch(false);
    if (bestEnemy != nullptr) {
        return bestEnemy;
    }

    return findBestMatch(true);
}

const GameModel::Player* GameModel::findNearestLivingPlayer(const Vec2& origin, bool preferNonBossTargets) const
{
    const Player* bestPlayer = nullptr;
    float bestDistance = 0.0F;

    for (const Player& player : players_) {
        if (!player.alive) {
            continue;
        }

        if (preferNonBossTargets && player.role == PlayerRole::finalBoss) {
            continue;
        }

        const float candidateDistance = distanceSquared(origin, player.position);
        if (bestPlayer == nullptr || candidateDistance < bestDistance) {
            bestPlayer = &player;
            bestDistance = candidateDistance;
        }
    }

    if (bestPlayer != nullptr || !preferNonBossTargets) {
        return bestPlayer;
    }

    return nullptr;
}

void GameModel::spawnPlayerProjectile(Player& player)
{
    Vec2 direction = normalized(player.aimDirection);

    if (player.autoAim) {
        if (const Enemy* target = findNearestEnemy(player.position)) {
            direction = normalized(target->position - player.position);
        }
    }

    if (lengthSquared(direction) <= kEpsilon) {
        direction = {1.0F, 0.0F};
    }

    if (lengthSquared(direction) <= kEpsilon) {
        direction = {1.0F, 0.0F};
    }

    const float cooldownScale = player.canLevel ? (1.0F + static_cast<float>(player.level - 1) * 0.15F) : 1.0F;
    const float weakenScale = player.weakenRemaining > 0.0F ? config_.weakenDamageMultiplier : 1.0F;
    const int baseDamage = player.canLevel ? config_.projectileDamage + (player.level - 1) : config_.projectileDamage;
    const int damage = std::max(1, static_cast<int>(std::round(static_cast<float>(baseDamage) * weakenScale)));

    projectiles_.push_back(Projectile {
        .id = nextProjectileId_++,
        .owner = player.id,
        .hostileToPlayers = false,
        .sourceKind = EnemyKind::warrior,
        .effectKind = ProjectileEffectKind::none,
        .position = player.position,
        .velocity = direction * config_.projectileSpeed,
        .damage = damage,
        .radius = config_.projectileRadius,
        .lifetimeRemaining = config_.projectileLifetime,
    });

    const bool useSupportCadence = player.role == PlayerRole::support && player.autoAim;
    const float baseCooldown = useSupportCadence ? config_.supportAutoFireCooldown : config_.playerFireCooldown;
    player.fireCooldownRemaining = baseCooldown / cooldownScale;
}

void GameModel::spawnPlayerBossProjectile(const Player& player, const Vec2& direction, int damage)
{
    Vec2 projectileDirection = normalized(direction);
    if (lengthSquared(projectileDirection) <= kEpsilon) {
        projectileDirection = {0.0F, 1.0F};
    }

    projectiles_.push_back(Projectile {
        .id = nextProjectileId_++,
        .owner = player.id,
        .hostileToPlayers = true,
        .sourceKind = EnemyKind::boss,
        .effectKind = ProjectileEffectKind::bossBurst,
        .position = player.position + projectileDirection * (player.radius + config_.projectileRadius + 4.0F),
        .velocity = projectileDirection * config_.finalBossProjectileSpeed,
        .damage = damage,
        .radius = config_.projectileRadius,
        .lifetimeRemaining = config_.finalBossProjectileLifetime,
    });
}

void GameModel::spawnEnemyProjectile(
    const Enemy& enemy,
    const Vec2& direction,
    float speed,
    float radius,
    float lifetime,
    int damage,
    ProjectileEffectKind effectKind)
{
    Vec2 projectileDirection = direction;
    if (lengthSquared(projectileDirection) <= kEpsilon) {
        projectileDirection = {0.0F, 1.0F};
    }

    projectiles_.push_back(Projectile {
        .id = nextProjectileId_++,
        .owner = PlayerId::one,
        .hostileToPlayers = true,
        .sourceKind = enemy.kind,
        .effectKind = effectKind,
        .position = enemy.position + projectileDirection * (enemy.radius + radius + 2.0F),
        .velocity = projectileDirection * speed,
        .damage = damage,
        .radius = radius,
        .lifetimeRemaining = lifetime,
    });
}

void GameModel::spawnBossProjectile(const Enemy& enemy, const Vec2& direction)
{
    Vec2 projectileDirection = direction;
    if (lengthSquared(projectileDirection) <= kEpsilon) {
        projectileDirection = {0.0F, 1.0F};
    }

    const float damageScale = enemy.enraged ? config_.bossEnragedDamageMultiplier : 1.0F;
    const int projectileDamage = static_cast<int>(std::ceil(static_cast<float>(config_.bossProjectileDamage) * damageScale));
    const int projectileCount = std::max(1, config_.bossBurstProjectileCount);
    const int centerIndex = projectileCount / 2;

    for (int index = 0; index < projectileCount; ++index) {
        const float angleOffset = static_cast<float>(index - centerIndex) * config_.bossBurstSpreadRadians;
        const Vec2 shotDirection = normalized(rotateVector(projectileDirection, angleOffset));
        spawnEnemyProjectile(
            enemy,
            shotDirection,
            config_.bossProjectileSpeed,
            config_.bossProjectileRadius,
            config_.bossProjectileLifetime,
            projectileDamage,
            ProjectileEffectKind::bossBurst);
    }
}

void GameModel::spawnBossRingBurst(const Enemy& enemy)
{
    const int projectileCount = config_.bossEntranceProjectileCount;
    if (projectileCount <= 0) {
        return;
    }

    for (int index = 0; index < projectileCount; ++index) {
        const float angle = static_cast<float>(index) * 6.2831853F / static_cast<float>(projectileCount);
        const Vec2 direction {std::cos(angle), std::sin(angle)};
        spawnEnemyProjectile(
            enemy,
            direction,
            config_.bossProjectileSpeed * 0.9F,
            config_.bossProjectileRadius,
            config_.bossProjectileLifetime,
            config_.bossProjectileDamage,
            ProjectileEffectKind::bossBurst);
    }
}

void GameModel::triggerPlayerBossBarrage(Player& player)
{
    const Player* survivor = findSurvivorPlayer();
    if (survivor == nullptr || !survivor->alive) {
        return;
    }

    const Vec2 baseDirection = normalized(survivor->position - player.position);
    const int projectileCount = std::max(1, config_.finalBossBarrageProjectileCount);
    const int centerIndex = projectileCount / 2;

    for (int index = 0; index < projectileCount; ++index) {
        const float angleOffset = static_cast<float>(index - centerIndex) * config_.finalBossBarrageSpreadRadians;
        spawnPlayerBossProjectile(
            player,
            rotateVector(baseDirection, angleOffset),
            config_.finalBossProjectileDamage);
    }

    addImpactEffect(ImpactEffectKind::bossBurst, player.position, player.radius * 1.8F, 0.35F);
    player.primarySkillCooldownRemaining = config_.finalBossBarrageCooldown;
}

void GameModel::triggerPlayerBossMeteor(Player& player)
{
    const Player* survivor = findSurvivorPlayer();
    if (survivor == nullptr || !survivor->alive) {
        return;
    }

    const int meteorCount = std::max(1, config_.finalBossMeteorCount);
    const float spacing = config_.finalBossRadius * 1.3F;
    const float startOffset = -0.5F * spacing * static_cast<float>(meteorCount - 1);

    for (int index = 0; index < meteorCount; ++index) {
        const float offsetX = startOffset + spacing * static_cast<float>(index);
        const Vec2 spawnPosition {
            std::clamp(survivor->position.x + offsetX, config_.finalBossMeteorRadius, config_.arenaWidth - config_.finalBossMeteorRadius),
            config_.finalBossMeteorRadius + 4.0F,
        };

        projectiles_.push_back(Projectile {
            .id = nextProjectileId_++,
            .owner = player.id,
            .hostileToPlayers = true,
            .sourceKind = EnemyKind::boss,
            .effectKind = ProjectileEffectKind::bossBurst,
            .position = spawnPosition,
            .velocity = {0.0F, config_.finalBossMeteorSpeed},
            .damage = config_.finalBossMeteorDamage,
            .radius = config_.finalBossMeteorRadius,
            .lifetimeRemaining = config_.finalBossProjectileLifetime,
        });
    }

    addImpactEffect(ImpactEffectKind::bossEntrance, survivor->position, config_.finalBossRadius * 2.4F, 0.5F);
    player.secondarySkillCooldownRemaining = config_.finalBossMeteorCooldown;
}

void GameModel::triggerPlayerBossSummon(Player& player)
{
    const int summonCount = randomInt(config_.finalBossSummonMinCount, config_.finalBossSummonMaxCount);
    const float minDistance = player.radius + config_.enemyRadius + 16.0F;
    const float maxDistance = player.radius + config_.enemyRadius + 46.0F;

    for (int index = 0; index < summonCount; ++index) {
        const float angle = randomFloat(0.0F, 6.2831853F);
        const float distanceFromBoss = randomFloat(minDistance, maxDistance);
        const Vec2 offset {
            std::cos(angle) * distanceFromBoss,
            std::sin(angle) * distanceFromBoss,
        };
        enemies_.push_back(buildEnemy(player.position + offset, randomSpecialEnemyKind()));
    }

    addImpactEffect(ImpactEffectKind::bossShield, player.position, player.radius * 2.2F, 0.4F);
    player.tertiarySkillCooldownRemaining = config_.finalBossSummonCooldown;
}

void GameModel::enterFinalePhase()
{
    Player* supportPlayer = findPlayer(PlayerId::one);
    Player* survivorPlayer = findSurvivorPlayer();
    if (supportPlayer == nullptr || survivorPlayer == nullptr || !supportPlayer->alive || !survivorPlayer->alive) {
        phase_ = GamePhase::victory;
        winner_ = survivorPlayer != nullptr ? std::optional<PlayerId> {survivorPlayer->id} : std::optional<PlayerId> {PlayerId::one};
        return;
    }

    phase_ = GamePhase::finale;
    winner_.reset();
    enemies_.clear();
    projectiles_.clear();
    pickups_.clear();
    effects_.clear();

    supportPlayer->role = PlayerRole::finalBoss;
    supportPlayer->maxHealth = config_.finalBossHealth;
    supportPlayer->health = config_.finalBossHealth;
    supportPlayer->radius = config_.playerRadius;
    supportPlayer->moveSpeed = config_.finalBossMoveSpeed;
    supportPlayer->contactDamage = config_.finalBossContactDamage;
    supportPlayer->autoAim = false;
    supportPlayer->canLevel = false;
    supportPlayer->fireCooldownRemaining = 0.0F;
    supportPlayer->primarySkillCooldownRemaining = 0.0F;
    supportPlayer->secondarySkillCooldownRemaining = 0.0F;
    supportPlayer->tertiarySkillCooldownRemaining = 0.0F;
    supportPlayer->position = resolveObstacleCollisions({config_.arenaWidth * 0.25F, config_.arenaHeight * 0.5F}, supportPlayer->radius);
    supportPlayer->aimDirection = {1.0F, 0.0F};
    supportPlayer->invulnerabilityRemaining = config_.finalBossInvulnerabilitySeconds;

    survivorPlayer->role = PlayerRole::survivor;
    survivorPlayer->radius = config_.playerRadius;
    survivorPlayer->moveSpeed = config_.playerMoveSpeed;
    survivorPlayer->contactDamage = 0;
    survivorPlayer->health = survivorPlayer->maxHealth;
    survivorPlayer->position = resolveObstacleCollisions({config_.arenaWidth * 0.75F, config_.arenaHeight * 0.5F}, survivorPlayer->radius);
    survivorPlayer->invulnerabilityRemaining = config_.playerInvulnerabilitySeconds;
    survivorPlayer->aimDirection = {-1.0F, 0.0F};

    addImpactEffect(ImpactEffectKind::bossEntrance, supportPlayer->position, supportPlayer->radius * 2.5F, 0.8F);
}

void GameModel::applyBossEnrage(Enemy& enemy)
{
    if (enemy.kind != EnemyKind::boss || enemy.enraged || enemy.health * 2 > enemy.maxHealth) {
        return;
    }

    enemy.enraged = true;
    enemy.contactDamage = static_cast<int>(std::ceil(static_cast<float>(config_.bossContactDamage) * config_.bossEnragedDamageMultiplier));
    enemy.moveSpeed = config_.bossMoveSpeed * config_.bossEnragedSpeedMultiplier;
    enemy.radius = config_.bossRadius * config_.bossEnragedSizeMultiplier;
    enemy.position = resolveObstacleCollisions(enemy.position, enemy.radius);
}

void GameModel::triggerBossShieldPhase(Enemy& enemy)
{
    enemy.summonShieldActive = true;
    enemy.summonCooldownRemaining = -1.0F;
    enemy.projectileCooldownRemaining = std::min(enemy.projectileCooldownRemaining, 0.4F);
    enemy.chargeCooldownRemaining = std::min(enemy.chargeCooldownRemaining, 0.8F);
    enemy.stompCooldownRemaining = std::min(enemy.stompCooldownRemaining, 0.8F);
    addImpactEffect(ImpactEffectKind::bossShield, enemy.position, enemy.radius * 2.2F, 0.5F);
}

void GameModel::queueBossSummons(const Enemy& enemy, std::vector<Enemy>& summons)
{
    const int summonCount = randomInt(config_.bossSummonMinCount, config_.bossSummonMaxCount);
    const float minDistance = enemy.radius + config_.enemyRadius + 12.0F;
    const float maxDistance = enemy.radius + config_.enemyRadius + 42.0F;

    for (int index = 0; index < summonCount; ++index) {
        const float angle = randomFloat(0.0F, 6.2831853F);
        const float distanceFromBoss = randomFloat(minDistance, maxDistance);
        const Vec2 offset {
            std::cos(angle) * distanceFromBoss,
            std::sin(angle) * distanceFromBoss,
        };
        summons.push_back(buildEnemy(enemy.position + offset, randomSpecialEnemyKind()));
    }
}

void GameModel::executeBossStomp(Enemy& enemy)
{
    const float damageScale = enemy.enraged ? config_.bossEnragedDamageMultiplier : 1.0F;
    const int stompDamage = static_cast<int>(std::ceil(static_cast<float>(config_.bossStompDamage) * damageScale));
    addImpactEffect(ImpactEffectKind::bossStomp, enemy.position, config_.bossStompRadius, 0.45F);

    for (Player& player : players_) {
        if (!player.alive || player.invulnerabilityRemaining > 0.0F) {
            continue;
        }

        if (distance(enemy.position, player.position) > config_.bossStompRadius + config_.playerRadius) {
            continue;
        }

        player.health = std::max(0, player.health - stompDamage);
        player.alive = player.health > 0;
        player.invulnerabilityRemaining = config_.playerInvulnerabilitySeconds;

        Vec2 knockbackDirection = normalized(player.position - enemy.position);
        if (lengthSquared(knockbackDirection) <= kEpsilon) {
            knockbackDirection = {0.0F, 1.0F};
        }

        player.position = moveWithObstacleCollisions(
            player.position,
            knockbackDirection * (config_.bossStompRadius * 0.35F),
            player.radius);
    }
}

void GameModel::startBossCharge(Enemy& enemy, const Vec2& direction)
{
    enemy.chargeRemaining = config_.bossChargeDuration;
    enemy.chargeDirection = lengthSquared(direction) <= kEpsilon ? Vec2 {0.0F, 1.0F} : direction;
    enemy.chargeCooldownRemaining = config_.bossChargeCooldown;
    addImpactEffect(ImpactEffectKind::bossEntrance, enemy.position, enemy.radius * 1.5F, 0.22F);
}

bool GameModel::hasObstacleLineOfSight(Vec2 from, Vec2 to, float padding) const
{
    return std::none_of(obstacles_.begin(), obstacles_.end(), [&](const Obstacle& obstacle) {
        return obstacle.alive && lineIntersectsExpandedRect(from, to, obstacle.bounds, padding);
    });
}

const GameModel::Obstacle* GameModel::findPrimaryBlockingObstacle(Vec2 from, Vec2 to, float padding) const
{
    const Obstacle* bestObstacle = nullptr;
    float bestDistanceSquared = 0.0F;

    for (const Obstacle& obstacle : obstacles_) {
        if (!obstacle.alive) {
            continue;
        }

        if (!lineIntersectsExpandedRect(from, to, obstacle.bounds, padding)) {
            continue;
        }

        const float candidateDistanceSquared = distanceSquared(from, closestPointInRect(from, obstacle.bounds));
        if (bestObstacle == nullptr || candidateDistanceSquared < bestDistanceSquared) {
            bestObstacle = &obstacle;
            bestDistanceSquared = candidateDistanceSquared;
        }
    }

    return bestObstacle;
}

GameModel::Obstacle* GameModel::findPrimaryBlockingObstacleMutable(Vec2 from, Vec2 to, float padding)
{
    Obstacle* bestObstacle = nullptr;
    float bestDistanceSquared = 0.0F;

    for (Obstacle& obstacle : obstacles_) {
        if (!obstacle.alive) {
            continue;
        }

        if (!lineIntersectsExpandedRect(from, to, obstacle.bounds, padding)) {
            continue;
        }

        const float candidateDistanceSquared = distanceSquared(from, closestPointInRect(from, obstacle.bounds));
        if (bestObstacle == nullptr || candidateDistanceSquared < bestDistanceSquared) {
            bestObstacle = &obstacle;
            bestDistanceSquared = candidateDistanceSquared;
        }
    }

    return bestObstacle;
}

Vec2 GameModel::chooseBossSearchTarget(const Enemy& enemy, Vec2 targetPosition) const
{
    const Vec2 toEnemy = normalized(enemy.position - targetPosition);
    const Vec2 fallbackDirection = lengthSquared(toEnemy) <= kEpsilon ? Vec2 {-1.0F, 0.0F} : toEnemy;
    const float preferredSign = enemy.navigationBias >= 0.0F ? 1.0F : -1.0F;
    const float baseRadius = std::max(enemy.radius * 2.0F, 64.0F);
    const Vec2 pursuitDirection = normalized(targetPosition - enemy.position);
    const float angleOffsets[] {
        1.5707963F * preferredSign,
        1.0471976F * preferredSign,
        2.0943951F * preferredSign,
        -1.5707963F * preferredSign,
        -1.0471976F * preferredSign,
        -2.0943951F * preferredSign,
        0.0F,
        3.1415926F,
    };

    float bestScore = -1000000.0F;
    Vec2 bestPosition = clampToArena(targetPosition, enemy.radius, config_.arenaWidth, config_.arenaHeight);
    const auto tryStableCornerCandidate = [&](Vec2 candidate) -> std::optional<Vec2> {
        candidate = clampToArena(candidate, enemy.radius, config_.arenaWidth, config_.arenaHeight);
        const Vec2 resolvedCandidate = resolveObstacleCollisions(candidate, enemy.radius);
        if (distance(candidate, resolvedCandidate) > enemy.radius * 0.8F) {
            return std::nullopt;
        }

        if (!hasObstacleLineOfSight(enemy.position, resolvedCandidate, 2.0F)) {
            return std::nullopt;
        }

        const Vec2 candidateDirection = normalized(resolvedCandidate - enemy.position);
        if (dot(candidateDirection, pursuitDirection) < 0.15F) {
            return std::nullopt;
        }

        return resolvedCandidate;
    };

    const auto considerCandidate = [&](Vec2 candidate, float structuralBonus, bool requireVisibleFromEnemy) {
        candidate = clampToArena(candidate, enemy.radius, config_.arenaWidth, config_.arenaHeight);
        const Vec2 resolvedCandidate = resolveObstacleCollisions(candidate, enemy.radius);
        const float repositionDistance = distance(candidate, resolvedCandidate);
        if (repositionDistance > enemy.radius * 0.8F) {
            return;
        }

        const bool candidateSeesTarget = hasObstacleLineOfSight(resolvedCandidate, targetPosition, 2.0F);
        const bool enemySeesCandidate = hasObstacleLineOfSight(enemy.position, resolvedCandidate, 2.0F);
        if (requireVisibleFromEnemy && !enemySeesCandidate) {
            return;
        }

        const float candidateDistance = distance(enemy.position, resolvedCandidate);
        const float targetDistance = distance(resolvedCandidate, targetPosition);
        const float continuityBonus = std::max(0.0F, baseRadius - distance(resolvedCandidate, enemy.trackedTargetPosition)) * 0.35F;
        const Vec2 candidateDirection = normalized(resolvedCandidate - enemy.position);
        const float pursuitAlignment = dot(candidateDirection, pursuitDirection);
        if (requireVisibleFromEnemy && pursuitAlignment < 0.15F) {
            return;
        }

        const float sidePreferenceBonus = requireVisibleFromEnemy
            ? 0.0F
            : (crossZ(pursuitDirection, candidateDirection) * preferredSign >= -0.02F ? 18.0F : -10.0F);
        const float score = (candidateSeesTarget ? 220.0F : 0.0F)
            + (enemySeesCandidate ? 35.0F : 0.0F)
            + continuityBonus
            + sidePreferenceBonus
            + structuralBonus
            + pursuitAlignment * 26.0F
            - candidateDistance * 0.9F
            - targetDistance * 0.45F;

        if (score > bestScore) {
            bestScore = score;
            bestPosition = resolvedCandidate;
        }
    };

    if (const Obstacle* blockingObstacle = findPrimaryBlockingObstacle(enemy.position, targetPosition, 2.0F);
        blockingObstacle != nullptr) {
        const float clearance = enemy.radius + 14.0F;
        const float minX = blockingObstacle->bounds.center.x - blockingObstacle->bounds.halfSize.x;
        const float maxX = blockingObstacle->bounds.center.x + blockingObstacle->bounds.halfSize.x;
        const float minY = blockingObstacle->bounds.center.y - blockingObstacle->bounds.halfSize.y;
        const float maxY = blockingObstacle->bounds.center.y + blockingObstacle->bounds.halfSize.y;
        const bool enemyOnLeft = enemy.position.x <= blockingObstacle->bounds.center.x;
        const bool enemyOnTop = enemy.position.y <= blockingObstacle->bounds.center.y;
        const bool targetOnLeft = targetPosition.x <= blockingObstacle->bounds.center.x;
        const bool targetOnTop = targetPosition.y <= blockingObstacle->bounds.center.y;
        const float targetSideX = (targetPosition.x - blockingObstacle->bounds.center.x) * preferredSign;
        const float targetSideY = (targetPosition.y - blockingObstacle->bounds.center.y) * preferredSign;
        const auto cornerPosition = [&](bool useLeftSide, bool useTopSide) {
            return Vec2 {
                useLeftSide ? minX - clearance : maxX + clearance,
                useTopSide ? minY - clearance : maxY + clearance,
            };
        };

        const std::array<Vec2, 4> preferredCorners {
            cornerPosition(enemyOnLeft, targetOnTop),
            cornerPosition(targetOnLeft, enemyOnTop),
            cornerPosition(enemyOnLeft, enemyOnTop),
            cornerPosition(targetOnLeft, targetOnTop),
        };

        for (const Vec2& candidate : preferredCorners) {
            if (const std::optional<Vec2> stableCorner = tryStableCornerCandidate(candidate); stableCorner.has_value()) {
                return *stableCorner;
            }
        }

        considerCandidate({minX - clearance, minY - clearance},
            (targetPosition.x < blockingObstacle->bounds.center.x ? 22.0F : 0.0F)
                + (targetPosition.y < blockingObstacle->bounds.center.y ? 22.0F : 0.0F)
                + (targetSideX <= 0.0F ? 6.0F : 0.0F)
                + (targetSideY <= 0.0F ? 6.0F : 0.0F),
            true);
        considerCandidate({maxX + clearance, minY - clearance},
            (targetPosition.x > blockingObstacle->bounds.center.x ? 22.0F : 0.0F)
                + (targetPosition.y < blockingObstacle->bounds.center.y ? 22.0F : 0.0F)
                + (targetSideX >= 0.0F ? 6.0F : 0.0F)
                + (targetSideY <= 0.0F ? 6.0F : 0.0F),
            true);
        considerCandidate({minX - clearance, maxY + clearance},
            (targetPosition.x < blockingObstacle->bounds.center.x ? 22.0F : 0.0F)
                + (targetPosition.y > blockingObstacle->bounds.center.y ? 22.0F : 0.0F)
                + (targetSideX <= 0.0F ? 6.0F : 0.0F)
                + (targetSideY >= 0.0F ? 6.0F : 0.0F),
            true);
        considerCandidate({maxX + clearance, maxY + clearance},
            (targetPosition.x > blockingObstacle->bounds.center.x ? 22.0F : 0.0F)
                + (targetPosition.y > blockingObstacle->bounds.center.y ? 22.0F : 0.0F)
                + (targetSideX >= 0.0F ? 6.0F : 0.0F)
                + (targetSideY >= 0.0F ? 6.0F : 0.0F),
            true);

        if (bestScore > -1000000.0F / 2.0F) {
            return bestPosition;
        }
    }

    for (float angleOffset : angleOffsets) {
        const Vec2 candidateDirection = normalized(rotateVector(fallbackDirection, angleOffset));
        if (lengthSquared(candidateDirection) <= kEpsilon) {
            continue;
        }

        considerCandidate(targetPosition + candidateDirection * baseRadius, -std::abs(angleOffset) * 6.0F, false);
    }

    return bestPosition;
}

Vec2 GameModel::chooseEnemyMovementDirection(const Enemy& enemy, Vec2 desiredDirection, Vec2 targetPosition, float moveDistance) const
{
    if (lengthSquared(desiredDirection) <= kEpsilon || moveDistance <= 0.0F) {
        return {};
    }

    desiredDirection = normalized(desiredDirection);
    const Vec2 directPosition = moveWithObstacleCollisions(enemy.position, desiredDirection * moveDistance, enemy.radius);
    const float directMoved = distance(enemy.position, directPosition);
    if (directMoved >= moveDistance * 0.85F) {
        return desiredDirection;
    }

    const float preferredSign = enemy.navigationBias >= 0.0F ? 1.0F : -1.0F;
    const float angleOffsets[] {
        0.0F,
        0.35F * preferredSign,
        -0.35F * preferredSign,
        0.7F * preferredSign,
        -0.7F * preferredSign,
        1.05F * preferredSign,
        -1.05F * preferredSign,
        1.4F * preferredSign,
        -1.4F * preferredSign,
    };

    float bestScore = -1000000.0F;
    Vec2 bestDirection = desiredDirection;

    for (float angleOffset : angleOffsets) {
        const Vec2 candidateDirection = normalized(rotateVector(desiredDirection, angleOffset));
        if (lengthSquared(candidateDirection) <= kEpsilon) {
            continue;
        }

        const Vec2 candidatePosition = moveWithObstacleCollisions(enemy.position, candidateDirection * moveDistance, enemy.radius);
        const Vec2 displacement = candidatePosition - enemy.position;
        const float movedDistance = length(displacement);
        if (movedDistance <= kEpsilon) {
            continue;
        }

        const Vec2 actualDirection = displacement * (1.0F / movedDistance);
        const float directionalAlignment = dot(actualDirection, desiredDirection);
        const float targetProgress = distance(enemy.position, targetPosition) - distance(candidatePosition, targetPosition);
        const float moveRatio = movedDistance / moveDistance;
        const float lateralTurn = crossZ(desiredDirection, actualDirection);
        const float sidePreferenceBonus = lateralTurn * preferredSign >= -0.02F ? moveDistance * 0.18F : -moveDistance * 0.12F;
        const float score = targetProgress
            + directionalAlignment * moveDistance * 0.35F
            + moveRatio * moveDistance * 0.2F
            + sidePreferenceBonus
            - std::abs(angleOffset) * 3.0F;

        if (score > bestScore) {
            bestScore = score;
            bestDirection = actualDirection;
        }
    }

    return bestDirection;
}

void GameModel::applyEnemyMovement(Enemy& enemy, Vec2 desiredDirection, Vec2 targetPosition, float moveDistance, float deltaSeconds)
{
    if (lengthSquared(desiredDirection) <= kEpsilon || moveDistance <= 0.0F) {
        enemy.stuckSeconds = 0.0F;
        return;
    }

    const Vec2 movementDirection = chooseEnemyMovementDirection(enemy, desiredDirection, targetPosition, moveDistance);
    const Vec2 previousPosition = enemy.position;
    enemy.position = moveWithObstacleCollisions(enemy.position, movementDirection * moveDistance, enemy.radius);

    const float movedDistance = distance(previousPosition, enemy.position);
    if (movedDistance < moveDistance * 0.3F) {
        enemy.stuckSeconds += deltaSeconds;
    } else {
        enemy.stuckSeconds = 0.0F;
        const float lateralTurn = crossZ(normalized(desiredDirection), normalized(movementDirection));
        if (std::abs(lateralTurn) >= 0.12F) {
            enemy.navigationBias = lateralTurn >= 0.0F ? 1.0F : -1.0F;
        }
    }

    const float stuckFlipThreshold = enemy.kind == EnemyKind::boss ? 0.45F : 0.35F;
    if (enemy.stuckSeconds >= stuckFlipThreshold) {
        enemy.navigationBias *= -1.0F;
        enemy.stuckSeconds = 0.0F;
    }
}

void GameModel::damageObstacle(Obstacle& obstacle, int damage, Vec2 impactPosition, float effectRadius, ImpactEffectKind effectKind)
{
    if (!obstacle.alive || damage <= 0) {
        return;
    }

    obstacle.health = std::max(0, obstacle.health - damage);
    addImpactEffect(effectKind, impactPosition, effectRadius, obstacle.health > 0 ? 0.14F : 0.24F);
    if (obstacle.health <= 0) {
        obstacle.alive = false;
        addImpactEffect(ImpactEffectKind::bossBurst, obstacle.bounds.center, std::max(obstacle.bounds.halfSize.x, obstacle.bounds.halfSize.y) * 1.1F, 0.28F);
    }
}

void GameModel::updateBossShieldState()
{
    for (Enemy& enemy : enemies_) {
        if (!enemy.alive || enemy.kind != EnemyKind::boss || !enemy.summonShieldActive || enemy.summonCooldownRemaining < 0.0F) {
            continue;
        }

        const bool minionsRemain = std::any_of(enemies_.begin(), enemies_.end(), [&enemy](const Enemy& other) {
            return other.alive && other.kind != EnemyKind::boss && other.id != enemy.id;
        });

        if (minionsRemain) {
            continue;
        }

        enemy.summonShieldActive = false;
        enemy.summonCooldownRemaining = config_.bossSummonInterval;
        addImpactEffect(ImpactEffectKind::bossShield, enemy.position, enemy.radius * 2.6F, 0.3F);
    }
}

void GameModel::separateEnemyFromPlayer(Enemy& enemy, const Player& player)
{
    const float minimumDistance = enemy.radius + config_.playerRadius + 0.01F;
    Vec2 direction = normalized(enemy.position - player.position);
    if (lengthSquared(direction) <= kEpsilon) {
        direction = {1.0F, 0.0F};
    }

    Vec2 candidate = resolveObstacleCollisions(player.position + direction * minimumDistance, enemy.radius);
    if (!overlaps(candidate, enemy.radius, player.position, config_.playerRadius)) {
        enemy.position = candidate;
        return;
    }

    candidate = resolveObstacleCollisions(player.position - direction * minimumDistance, enemy.radius);
    if (!overlaps(candidate, enemy.radius, player.position, config_.playerRadius)) {
        enemy.position = candidate;
        return;
    }

    const Vec2 fallbackDirections[] = {
        {1.0F, 0.0F},
        {-1.0F, 0.0F},
        {0.0F, 1.0F},
        {0.0F, -1.0F},
    };

    for (const Vec2& fallback : fallbackDirections) {
        candidate = resolveObstacleCollisions(player.position + fallback * minimumDistance, enemy.radius);
        if (!overlaps(candidate, enemy.radius, player.position, config_.playerRadius)) {
            enemy.position = candidate;
            return;
        }
    }
}

void GameModel::addImpactEffect(ImpactEffectKind kind, Vec2 position, float radius, float duration)
{
    effects_.push_back(ImpactEffect {
        .kind = kind,
        .position = position,
        .radius = radius,
        .remainingSeconds = duration,
    });
}

void GameModel::applyHostileProjectileToPlayer(Player& player, const Projectile& projectile)
{
    player.health = std::max(0, player.health - projectile.damage);
    player.alive = player.health > 0;
    player.invulnerabilityRemaining = config_.playerInvulnerabilitySeconds;

    switch (projectile.effectKind) {
    case ProjectileEffectKind::archerShot:
        addImpactEffect(ImpactEffectKind::archerHit, player.position, player.maxHealth > 0 ? player.radius * 1.8F : player.radius, 0.3F);
        break;
    case ProjectileEffectKind::mageSlow:
        player.slowRemaining = std::max(player.slowRemaining, config_.slowDuration);
        addImpactEffect(ImpactEffectKind::mageSlow, player.position, player.radius * 1.8F, 0.45F);
        break;
    case ProjectileEffectKind::mageWeaken:
        player.weakenRemaining = std::max(player.weakenRemaining, config_.weakenDuration);
        addImpactEffect(ImpactEffectKind::mageWeaken, player.position, player.radius * 1.9F, 0.45F);
        break;
    case ProjectileEffectKind::mageSilence:
        player.silenceRemaining = std::max(player.silenceRemaining, config_.silenceDuration);
        addImpactEffect(ImpactEffectKind::mageSilence, player.position, player.radius * 2.0F, 0.45F);
        break;
    case ProjectileEffectKind::bossBurst:
        addImpactEffect(ImpactEffectKind::bossBurst, player.position, player.radius * 1.6F, 0.28F);
        break;
    case ProjectileEffectKind::none:
        break;
    }
}

void GameModel::updatePlayers(float deltaSeconds)
{
    for (Player& player : players_) {
        if (!player.alive) {
            continue;
        }

        player.primarySkillCooldownRemaining = std::max(0.0F, player.primarySkillCooldownRemaining - deltaSeconds);
        player.secondarySkillCooldownRemaining = std::max(0.0F, player.secondarySkillCooldownRemaining - deltaSeconds);
        player.tertiarySkillCooldownRemaining = std::max(0.0F, player.tertiarySkillCooldownRemaining - deltaSeconds);

        const PlayerInput& input = inputs_[indexForPlayer(player.id)];
        if (lengthSquared(input.aimDirection) > kEpsilon) {
            player.aimDirection = normalized(input.aimDirection);
        }

        const Vec2 moveDirection = normalized({input.moveX, input.moveY});
        const float moveScale = player.slowRemaining > 0.0F ? config_.slowMoveMultiplier : 1.0F;
        player.position = moveWithObstacleCollisions(
            player.position,
            moveDirection * (player.moveSpeed * moveScale * deltaSeconds),
            player.radius);

        if (phase_ == GamePhase::finale && player.role == PlayerRole::finalBoss) {
            if (input.primarySkill && player.primarySkillCooldownRemaining <= 0.0F && player.silenceRemaining <= 0.0F) {
                triggerPlayerBossBarrage(player);
            }
            if (input.secondarySkill && player.secondarySkillCooldownRemaining <= 0.0F && player.silenceRemaining <= 0.0F) {
                triggerPlayerBossMeteor(player);
            }
            if (input.tertiarySkill && player.tertiarySkillCooldownRemaining <= 0.0F) {
                triggerPlayerBossSummon(player);
            }
            continue;
        }

        const bool shouldAutoFire = player.autoAim && phase_ != GamePhase::finale;
        if ((input.firing || shouldAutoFire) && player.silenceRemaining <= 0.0F && player.fireCooldownRemaining <= 0.0F) {
            spawnPlayerProjectile(player);
        }
    }
}

void GameModel::updateEnemies(float deltaSeconds)
{
    if (phase_ == GamePhase::victory || phase_ == GamePhase::defeat) {
        return;
    }

    std::vector<Enemy> summons {};

    for (Enemy& enemy : enemies_) {
        if (!enemy.alive) {
            continue;
        }

        if (enemy.kind == EnemyKind::boss) {
            applyBossEnrage(enemy);
            enemy.invulnerabilityRemaining = std::max(0.0F, enemy.invulnerabilityRemaining - deltaSeconds);
            enemy.chargeCooldownRemaining = std::max(0.0F, enemy.chargeCooldownRemaining - deltaSeconds);
            enemy.stompCooldownRemaining = std::max(0.0F, enemy.stompCooldownRemaining - deltaSeconds);
            enemy.chargeRemaining = std::max(0.0F, enemy.chargeRemaining - deltaSeconds);
            enemy.targetMemoryRemaining = std::max(0.0F, enemy.targetMemoryRemaining - deltaSeconds);
        }

        if (enemy.kind == EnemyKind::boss || enemy.kind == EnemyKind::archer || enemy.kind == EnemyKind::mage) {
            enemy.projectileCooldownRemaining = std::max(0.0F, enemy.projectileCooldownRemaining - deltaSeconds);
        }

        if (enemy.kind == EnemyKind::boss) {
            if (enemy.summonCooldownRemaining >= 0.0F) {
                enemy.summonCooldownRemaining = std::max(0.0F, enemy.summonCooldownRemaining - deltaSeconds);
            }
        }

        const Player* target = findNearestLivingPlayer(enemy.position, true);
        if (target == nullptr) {
            continue;
        }

        Vec2 targetPosition = target->position;
        bool canSeeTarget = true;
        const Obstacle* blockingObstacle = nullptr;
        bool shouldBlindCharge = false;
        if (enemy.kind == EnemyKind::boss) {
            canSeeTarget = hasObstacleLineOfSight(enemy.position, target->position, 2.0F);
            if (canSeeTarget) {
                enemy.hiddenSightLossSeconds = 0.0F;
                enemy.trackedTargetPosition = target->position;
                enemy.targetMemoryRemaining = 0.85F;
            } else {
                enemy.hiddenSightLossSeconds += deltaSeconds;
                blockingObstacle = findPrimaryBlockingObstacle(enemy.position, target->position, 2.0F);
                const bool reachedTrackedPoint = distance(enemy.position, enemy.trackedTargetPosition) <= std::max(24.0F, enemy.radius * 0.8F);
                const bool shouldRefreshHiddenTarget = enemy.targetMemoryRemaining <= 0.0F
                    || reachedTrackedPoint
                    || (enemy.stuckSeconds > 0.65F && enemy.targetMemoryRemaining <= 0.12F);
                if (blockingObstacle != nullptr
                    && enemy.hiddenSightLossSeconds >= config_.bossBlindChargeDelay
                    && enemy.chargeCooldownRemaining <= 0.0F
                    && distance(enemy.position, target->position) >= config_.bossChargeMinDistance * 0.75F
                    && randomFloat(0.0F, 1.0F) <= config_.bossBlindChargeChance) {
                    shouldBlindCharge = true;
                }
                if (shouldRefreshHiddenTarget) {
                    enemy.trackedTargetPosition = chooseBossSearchTarget(enemy, target->position);
                    enemy.targetMemoryRemaining = 0.7F;
                }
                targetPosition = enemy.trackedTargetPosition;
            }
        }

        const Vec2 direction = normalized(targetPosition - enemy.position);
        const float targetDistance = distance(enemy.position, targetPosition);
        Vec2 movementDirection = direction;
        bool allowMovement = true;

        switch (enemy.kind) {
        case EnemyKind::boss:
            if (enemy.entranceBurstPending) {
                addImpactEffect(ImpactEffectKind::bossEntrance, enemy.position, enemy.radius * 2.8F, 0.6F);
                spawnBossRingBurst(enemy);
                enemy.entranceBurstPending = false;
                enemy.projectileCooldownRemaining = config_.bossProjectileCooldown;
                allowMovement = false;
                break;
            }

            if (enemy.summonShieldActive && enemy.summonCooldownRemaining < 0.0F) {
                queueBossSummons(enemy, summons);
                enemy.summonCooldownRemaining = 9999.0F;
                allowMovement = false;
                break;
            }

            if (enemy.chargeRemaining > 0.0F) {
                const Vec2 previousPosition = enemy.position;
                const float attemptedDistance = config_.bossChargeSpeed * deltaSeconds;
                enemy.position = moveWithObstacleCollisions(
                    enemy.position,
                    enemy.chargeDirection * attemptedDistance,
                    enemy.radius);
                const float movedDistance = distance(previousPosition, enemy.position);
                if (movedDistance < attemptedDistance * 0.45F) {
                    Obstacle* blockingChargeObstacle = findPrimaryBlockingObstacleMutable(
                        previousPosition,
                        previousPosition + enemy.chargeDirection * attemptedDistance,
                        enemy.radius);
                    if (blockingChargeObstacle == nullptr) {
                        float bestDistanceSquared = (enemy.radius + 14.0F) * (enemy.radius + 14.0F);
                        for (Obstacle& obstacle : obstacles_) {
                            if (!obstacle.alive) {
                                continue;
                            }

                            const float candidateDistanceSquared = distanceSquared(enemy.position, closestPointInRect(enemy.position, obstacle.bounds));
                            if (candidateDistanceSquared <= bestDistanceSquared) {
                                bestDistanceSquared = candidateDistanceSquared;
                                blockingChargeObstacle = &obstacle;
                            }
                        }
                    }

                    if (blockingChargeObstacle != nullptr) {
                        damageObstacle(
                            *blockingChargeObstacle,
                            config_.bossChargeObstacleDamage,
                            closestPointInRect(enemy.position + enemy.chargeDirection * enemy.radius, blockingChargeObstacle->bounds),
                            enemy.radius * 1.1F,
                            ImpactEffectKind::bossBurst);
                    }
                    enemy.chargeRemaining = 0.0F;
                    enemy.navigationBias *= -1.0F;
                }
                allowMovement = false;
                break;
            }

            if (!canSeeTarget && shouldBlindCharge) {
                startBossCharge(enemy, normalized(target->position - enemy.position));
                allowMovement = false;
                break;
            }

            if (canSeeTarget && targetDistance <= config_.bossStompTriggerDistance && enemy.stompCooldownRemaining <= 0.0F) {
                executeBossStomp(enemy);
                enemy.stompCooldownRemaining = config_.bossStompCooldown;
                allowMovement = false;
                break;
            }

            if (canSeeTarget
                && targetDistance >= config_.bossChargeMinDistance
                && targetDistance <= config_.bossRangedAttackDistance * 1.8F
                && enemy.chargeCooldownRemaining <= 0.0F) {
                startBossCharge(enemy, direction);
                allowMovement = false;
                break;
            }

            if (canSeeTarget && targetDistance > config_.bossRangedAttackDistance && enemy.projectileCooldownRemaining <= 0.0F) {
                spawnBossProjectile(enemy, direction);
                enemy.projectileCooldownRemaining += config_.bossProjectileCooldown;
            } else if (canSeeTarget && enemy.summonShieldActive && enemy.projectileCooldownRemaining <= 0.0F) {
                spawnBossProjectile(enemy, direction);
                enemy.projectileCooldownRemaining += config_.bossProjectileCooldown * 0.85F;
            }
            break;
        case EnemyKind::archer:
            if (targetDistance <= enemy.attackRange && enemy.projectileCooldownRemaining <= 0.0F) {
                spawnEnemyProjectile(
                    enemy,
                    direction,
                    config_.archerProjectileSpeed,
                    config_.archerProjectileRadius,
                    config_.archerProjectileLifetime,
                    config_.archerProjectileDamage,
                    ProjectileEffectKind::archerShot);
                enemy.projectileCooldownRemaining += config_.archerProjectileCooldown;
            }
            if (targetDistance < config_.playerRadius + enemy.radius + 36.0F) {
                movementDirection = normalized(enemy.position - target->position);
            } else if (targetDistance <= enemy.attackRange * 0.9F) {
                allowMovement = false;
            }
            break;
        case EnemyKind::mage:
            if (targetDistance <= enemy.attackRange && enemy.projectileCooldownRemaining <= 0.0F) {
                const int spellIndex = randomInt(0, 2);
                const ProjectileEffectKind spellKind = spellIndex == 0
                    ? ProjectileEffectKind::mageSlow
                    : (spellIndex == 1 ? ProjectileEffectKind::mageWeaken : ProjectileEffectKind::mageSilence);
                spawnEnemyProjectile(
                    enemy,
                    direction,
                    config_.mageProjectileSpeed,
                    config_.mageProjectileRadius,
                    config_.mageProjectileLifetime,
                    config_.mageProjectileDamage,
                    spellKind);
                enemy.projectileCooldownRemaining += config_.mageProjectileCooldown;
            }
            if (targetDistance < config_.playerRadius + enemy.radius + 42.0F) {
                movementDirection = normalized(enemy.position - target->position);
            } else if (targetDistance <= enemy.attackRange * 0.88F) {
                allowMovement = false;
            }
            break;
        case EnemyKind::warrior:
            break;
        }

        if (allowMovement && lengthSquared(movementDirection) > kEpsilon) {
            applyEnemyMovement(enemy, movementDirection, target->position, enemy.moveSpeed * deltaSeconds, deltaSeconds);
        }
    }

    enemies_.insert(enemies_.end(), summons.begin(), summons.end());
}

void GameModel::updateProjectiles(float deltaSeconds)
{
    for (Projectile& projectile : projectiles_) {
        if (!projectile.alive) {
            continue;
        }

        projectile.position += projectile.velocity * deltaSeconds;
        projectile.lifetimeRemaining -= deltaSeconds;

        const bool insideArena = projectile.position.x >= 0.0F
            && projectile.position.x <= config_.arenaWidth
            && projectile.position.y >= 0.0F
            && projectile.position.y <= config_.arenaHeight;

        if (!insideArena || projectile.lifetimeRemaining <= 0.0F) {
            projectile.alive = false;
            continue;
        }

        for (Obstacle& obstacle : obstacles_) {
            if (!obstacle.alive || !overlapsRect(projectile.position, projectile.radius, obstacle.bounds)) {
                continue;
            }

            damageObstacle(
                obstacle,
                config_.projectileObstacleDamage,
                projectile.position,
                projectile.radius * 2.0F,
                projectile.hostileToPlayers && projectile.sourceKind == EnemyKind::boss ? ImpactEffectKind::bossBurst : ImpactEffectKind::archerHit);
            projectile.alive = false;
            break;
        }
    }
}

void GameModel::updatePickups()
{
    for (Pickup& pickup : pickups_) {
        if (!pickup.alive) {
            continue;
        }

        for (Player& player : players_) {
            if (!player.alive) {
                continue;
            }

            if (!overlaps(player.position, player.radius, pickup.position, pickup.radius)) {
                continue;
            }

            if (player.canLevel) {
                awardExperience(player, pickup.amount);
            } else if (Player* survivor = findSurvivorPlayer(); survivor != nullptr && survivor->alive && survivor->canLevel) {
                awardExperience(*survivor, pickup.amount);
            }
            pickup.alive = false;
            break;
        }
    }
}

void GameModel::updateEffects(float deltaSeconds)
{
    for (ImpactEffect& effect : effects_) {
        effect.remainingSeconds = std::max(0.0F, effect.remainingSeconds - deltaSeconds);
    }
}

void GameModel::processProjectileHits()
{
    for (Projectile& projectile : projectiles_) {
        if (!projectile.alive) {
            continue;
        }

        bool consumed = false;

        if (projectile.hostileToPlayers) {
            for (Player& player : players_) {
                if (!player.alive || player.invulnerabilityRemaining > 0.0F) {
                    continue;
                }

                if (phase_ == GamePhase::finale) {
                    if (player.role == PlayerRole::finalBoss || player.id == projectile.owner) {
                        continue;
                    }
                }

                if (!overlaps(projectile.position, projectile.radius, player.position, player.radius)) {
                    continue;
                }

                applyHostileProjectileToPlayer(player, projectile);
                projectile.alive = false;
                consumed = true;
                break;
            }
        } else {
            if (phase_ == GamePhase::finale) {
                Player* bossPlayer = findFinalBossPlayer();
                if (bossPlayer != nullptr
                    && bossPlayer->alive
                    && bossPlayer->id != projectile.owner
                    && bossPlayer->invulnerabilityRemaining <= 0.0F
                    && overlaps(projectile.position, projectile.radius, bossPlayer->position, bossPlayer->radius)) {
                    bossPlayer->health = std::max(0, bossPlayer->health - projectile.damage);
                    bossPlayer->alive = bossPlayer->health > 0;
                    bossPlayer->invulnerabilityRemaining = config_.finalBossInvulnerabilitySeconds;
                    addImpactEffect(ImpactEffectKind::bossBurst, projectile.position, bossPlayer->radius * 1.2F, 0.25F);
                    projectile.alive = false;
                    consumed = true;
                }
            }

            for (Enemy& enemy : enemies_) {
                if (consumed || !enemy.alive) {
                    continue;
                }

                if (!overlaps(projectile.position, projectile.radius, enemy.position, enemy.radius)) {
                    continue;
                }

                projectile.alive = false;
                consumed = true;
                if (enemy.kind == EnemyKind::boss) {
                    if (enemy.invulnerabilityRemaining > 0.0F || enemy.summonShieldActive) {
                        addImpactEffect(
                            enemy.invulnerabilityRemaining > 0.0F ? ImpactEffectKind::bossEntrance : ImpactEffectKind::bossShield,
                            projectile.position,
                            enemy.radius * 1.25F,
                            config_.bossShieldBlockEffectDuration);
                        break;
                    }

                    const std::array<float, 3> phaseThresholds {0.75F, 0.5F, 0.25F};
                    enemy.health = std::max(0, enemy.health - projectile.damage);

                    if (enemy.bossThresholdsTriggered < static_cast<int>(phaseThresholds.size())) {
                        const int thresholdHealth = static_cast<int>(std::ceil(static_cast<float>(enemy.maxHealth) * phaseThresholds[enemy.bossThresholdsTriggered]));
                        if (enemy.health <= thresholdHealth && enemy.health > 0) {
                            enemy.health = thresholdHealth;
                            ++enemy.bossThresholdsTriggered;
                            triggerBossShieldPhase(enemy);
                        }
                    }

                    enemy.alive = enemy.health > 0;
                    if (!enemy.alive) {
                        handleBossDefeat();
                    }
                } else {
                    enemy.health = std::max(0, enemy.health - projectile.damage);
                    enemy.alive = enemy.health > 0;

                    if (!enemy.alive) {
                        pickups_.push_back(Pickup {
                            .id = nextPickupId_++,
                            .kind = PickupKind::experience,
                            .position = enemy.position,
                            .amount = config_.experiencePickupValue,
                            .radius = config_.pickupRadius,
                        });
                    }
                }

                break;
            }
        }

        if (consumed && phase_ == GamePhase::victory) {
            break;
        }
    }
}

void GameModel::processEnemyContacts()
{
    for (Enemy& enemy : enemies_) {
        if (!enemy.alive) {
            continue;
        }

        for (Player& player : players_) {
            if (!player.alive || player.role == PlayerRole::finalBoss) {
                continue;
            }

            if (!overlaps(enemy.position, enemy.radius, player.position, player.radius)) {
                continue;
            }

            if (player.invulnerabilityRemaining <= 0.0F) {
                player.health = std::max(0, player.health - enemy.contactDamage);
                player.alive = player.health > 0;
                player.invulnerabilityRemaining = config_.playerInvulnerabilitySeconds;
                addImpactEffect(
                    enemy.kind == EnemyKind::boss ? ImpactEffectKind::bossMelee : ImpactEffectKind::warriorMelee,
                    player.position,
                    enemy.kind == EnemyKind::boss ? enemy.radius * 1.2F : enemy.radius * 1.05F,
                    enemy.kind == EnemyKind::boss ? 0.35F : 0.25F);
            }

            separateEnemyFromPlayer(enemy, player);
        }
    }
}

void GameModel::processFinaleContacts()
{
    if (phase_ != GamePhase::finale) {
        return;
    }

    Player* bossPlayer = findFinalBossPlayer();
    Player* survivor = findSurvivorPlayer();
    if (bossPlayer == nullptr || survivor == nullptr || !bossPlayer->alive || !survivor->alive) {
        return;
    }

    if (survivor->invulnerabilityRemaining > 0.0F) {
        return;
    }

    if (!overlaps(bossPlayer->position, bossPlayer->radius, survivor->position, survivor->radius)) {
        return;
    }

    survivor->health = std::max(0, survivor->health - bossPlayer->contactDamage);
    survivor->alive = survivor->health > 0;
    survivor->invulnerabilityRemaining = config_.playerInvulnerabilitySeconds;
    addImpactEffect(ImpactEffectKind::bossMelee, survivor->position, bossPlayer->radius * 1.2F, 0.35F);

    Vec2 direction = normalized(survivor->position - bossPlayer->position);
    if (lengthSquared(direction) <= kEpsilon) {
        direction = {1.0F, 0.0F};
    }

    survivor->position = moveWithObstacleCollisions(
        survivor->position,
        direction * (bossPlayer->radius * 0.8F),
        survivor->radius);
}

void GameModel::removeDeadEntities()
{
    obstacles_.erase(
        std::remove_if(obstacles_.begin(), obstacles_.end(), [](const Obstacle& obstacle) { return !obstacle.alive; }),
        obstacles_.end());

    enemies_.erase(
        std::remove_if(enemies_.begin(), enemies_.end(), [](const Enemy& enemy) { return !enemy.alive; }),
        enemies_.end());

    projectiles_.erase(
        std::remove_if(projectiles_.begin(), projectiles_.end(), [](const Projectile& projectile) { return !projectile.alive; }),
        projectiles_.end());

    pickups_.erase(
        std::remove_if(pickups_.begin(), pickups_.end(), [](const Pickup& pickup) { return !pickup.alive; }),
        pickups_.end());

    effects_.erase(
        std::remove_if(effects_.begin(), effects_.end(), [](const ImpactEffect& effect) { return effect.remainingSeconds <= 0.0F; }),
        effects_.end());
}

void GameModel::trySpawnEnemyWave(float deltaSeconds)
{
    spawnTimerSeconds_ -= deltaSeconds;
    while (spawnTimerSeconds_ <= 0.0F) {
        const Vec2 spawnPosition = config_.randomizeEnemySpawnPosition
            ? randomArenaEdgePosition(config_.enemyRadius)
            : Vec2 {config_.enemyRadius, config_.arenaHeight * 0.5F};
        spawnEnemy(spawnPosition, randomSpecialEnemyKind());
        spawnTimerSeconds_ += nextSpawnInterval();
    }
}

void GameModel::tryEnterBossPhase()
{
    if (bossSpawned_ || elapsedSeconds_ < bossSpawnTriggerSeconds_) {
        return;
    }

    const Vec2 bossSpawnPosition = config_.randomizeBossSpawnPosition
        ? randomArenaEdgePosition(config_.bossRadius)
        : Vec2 {config_.arenaWidth * 0.5F, config_.bossRadius + 16.0F};
    spawnEnemy(bossSpawnPosition, EnemyKind::boss);
}

void GameModel::handleBossDefeat()
{
    enemies_.clear();
    projectiles_.clear();
    pickups_.clear();
    effects_.clear();

    if (config_.enableSecondPlayer) {
        const int livingPlayers = static_cast<int>(std::count_if(players_.begin(), players_.end(), [](const Player& player) { return player.alive; }));
        if (livingPlayers >= 2) {
            enterFinalePhase();
            return;
        }
    }

    phase_ = GamePhase::victory;
    if (const Player* survivor = findSurvivorPlayer(); survivor != nullptr) {
        winner_ = survivor->id;
    } else {
        winner_ = PlayerId::one;
    }
}

void GameModel::awardExperience(Player& player, int amount)
{
    if (!player.canLevel) {
        return;
    }

    player.experience += amount;

    while (player.experience >= config_.experiencePerLevel * player.level) {
        player.experience -= config_.experiencePerLevel * player.level;
        ++player.level;
        ++player.maxHealth;
        player.health = std::min(player.maxHealth, player.health + 1);
    }
}

void GameModel::syncSnapshot()
{
    snapshot_.players.clear();
    snapshot_.enemies.clear();
    snapshot_.projectiles.clear();
    snapshot_.obstacles.clear();
    snapshot_.pickups.clear();
    snapshot_.effects.clear();

    for (const Player& player : players_) {
        snapshot_.players.push_back(PlayerSnapshot {
            .id = player.id,
            .role = player.role,
            .position = player.position,
            .aimDirection = player.aimDirection,
            .radius = player.radius,
            .health = player.health,
            .maxHealth = player.maxHealth,
            .level = player.level,
            .experience = player.experience,
            .experienceToNextLevel = player.canLevel ? (config_.experiencePerLevel * player.level) : 0,
            .autoAim = player.autoAim,
            .slowRemaining = player.slowRemaining,
            .weakenRemaining = player.weakenRemaining,
            .silenceRemaining = player.silenceRemaining,
            .damageMultiplier = player.weakenRemaining > 0.0F ? config_.weakenDamageMultiplier : 1.0F,
            .alive = player.alive,
        });
    }

    for (const Enemy& enemy : enemies_) {
        snapshot_.enemies.push_back(EnemySnapshot {
            .id = enemy.id,
            .kind = enemy.kind,
            .position = enemy.position,
            .radius = enemy.radius,
            .health = enemy.health,
            .maxHealth = enemy.maxHealth,
            .invulnerable = enemy.invulnerabilityRemaining > 0.0F,
            .shielded = enemy.summonShieldActive,
            .charging = enemy.chargeRemaining > 0.0F,
            .alive = enemy.alive,
        });
    }

    for (const Projectile& projectile : projectiles_) {
        snapshot_.projectiles.push_back(ProjectileSnapshot {
            .id = projectile.id,
            .owner = projectile.owner,
            .hostileToPlayers = projectile.hostileToPlayers,
            .sourceKind = projectile.sourceKind,
            .effectKind = projectile.effectKind,
            .position = projectile.position,
            .velocity = projectile.velocity,
            .radius = projectile.radius,
            .damage = projectile.damage,
        });
    }

    for (const Obstacle& obstacle : obstacles_) {
        if (!obstacle.alive) {
            continue;
        }

        snapshot_.obstacles.push_back(ObstacleSnapshot {
            .id = obstacle.id,
            .center = obstacle.bounds.center,
            .halfSize = obstacle.bounds.halfSize,
            .health = obstacle.health,
            .maxHealth = obstacle.maxHealth,
        });
    }

    for (const Pickup& pickup : pickups_) {
        snapshot_.pickups.push_back(PickupSnapshot {
            .id = pickup.id,
            .kind = pickup.kind,
            .position = pickup.position,
            .radius = pickup.radius,
            .amount = pickup.amount,
        });
    }

    for (const ImpactEffect& effect : effects_) {
        snapshot_.effects.push_back(ImpactEffectSnapshot {
            .kind = effect.kind,
            .position = effect.position,
            .radius = effect.radius,
            .remainingSeconds = effect.remainingSeconds,
        });
    }

    const bool bossActive = std::any_of(enemies_.begin(), enemies_.end(), [](const Enemy& enemy) {
        return enemy.alive && enemy.kind == EnemyKind::boss;
    }) || std::any_of(players_.begin(), players_.end(), [](const Player& player) {
        return player.alive && player.role == PlayerRole::finalBoss;
    });

    snapshot_.hud = HudSnapshot {
        .phase = phase_,
        .elapsedSeconds = elapsedSeconds_,
        .phaseSecondsRemaining = 0.0F,
        .aliveEnemyCount = static_cast<int>(std::count_if(enemies_.begin(), enemies_.end(), [](const Enemy& enemy) { return enemy.alive; })),
        .bossActive = bossActive,
        .winner = winner_,
    };
}

float GameModel::currentSpawnInterval() const
{
    const float interval = config_.spawnIntervalBase - elapsedSeconds_ * config_.spawnDifficultyRamp;
    return std::max(config_.spawnIntervalFloor, interval);
}

float GameModel::nextSpawnInterval()
{
    const float interval = currentSpawnInterval();
    if (config_.spawnIntervalJitterRatio <= 0.0F) {
        return interval;
    }

    const float jitter = interval * config_.spawnIntervalJitterRatio;
    return std::max(config_.spawnIntervalFloor, interval + randomFloat(-jitter, jitter));
}

float GameModel::nextBossSpawnTriggerTime()
{
    if (config_.bossSpawnDelayJitter <= 0.0F) {
        return config_.survivalDuration;
    }

    return config_.survivalDuration + randomFloat(0.0F, config_.bossSpawnDelayJitter);
}

Vec2 GameModel::randomArenaEdgePosition(float radius)
{
    switch (randomInt(0, 3)) {
    case 0:
        return {radius, randomFloat(radius, config_.arenaHeight - radius)};
    case 1:
        return {config_.arenaWidth - radius, randomFloat(radius, config_.arenaHeight - radius)};
    case 2:
        return {randomFloat(radius, config_.arenaWidth - radius), radius};
    default:
        return {randomFloat(radius, config_.arenaWidth - radius), config_.arenaHeight - radius};
    }
}

int GameModel::randomInt(int minValue, int maxValue)
{
    std::uniform_int_distribution<int> distribution(minValue, maxValue);
    return distribution(random_);
}

float GameModel::randomFloat(float minValue, float maxValue)
{
    std::uniform_real_distribution<float> distribution(minValue, maxValue);
    return distribution(random_);
}

}  // namespace shooter
