#include "model/GameModel.h"

#include <algorithm>

namespace shooter {

namespace {

constexpr float kEpsilon = 0.0001F;

constexpr std::size_t playerIndex(PlayerId id)
{
    return id == PlayerId::one ? 0U : 1U;
}

Vec2 clampToArena(const Vec2& position, float radius, float width, float height)
{
    return {
        std::clamp(position.x, radius, width - radius),
        std::clamp(position.y, radius, height - radius),
    };
}

}  // namespace

GameModel::GameModel(QObject* parent)
    : GameModel(GameConfig {}, parent)
{
}

GameModel::GameModel(GameConfig config, QObject* parent)
    : QObject(parent)
    , config_(config)
{
    restart();
}

void GameModel::restart()
{
    phase_ = GamePhase::playing;
    elapsedSeconds_ = 0.0F;
    nextProjectileId_ = 1;
    nextEnemyId_ = 1;
    spawnSequence_ = 0;
    defeatedEnemyCount_ = 0;
    enemySpawnCooldownRemaining_ = config_.initialEnemySpawnDelay;
    inputs_ = {};
    projectiles_.clear();
    enemies_.clear();
    players_[playerIndex(PlayerId::one)] = Player {
        .id = PlayerId::one,
        .position = {config_.arenaWidth * 0.42F, config_.arenaHeight * 0.5F},
        .aimDirection = {1.0F, 0.0F},
        .radius = config_.playerRadius,
        .moveSpeed = config_.playerMoveSpeed,
        .health = config_.playerMaxHealth,
        .maxHealth = config_.playerMaxHealth,
    };
    players_[playerIndex(PlayerId::two)] = Player {
        .id = PlayerId::two,
        .position = {config_.arenaWidth * 0.58F, config_.arenaHeight * 0.5F},
        .aimDirection = {1.0F, 0.0F},
        .radius = config_.playerRadius,
        .moveSpeed = config_.playerMoveSpeed,
        .health = config_.playerMaxHealth,
        .maxHealth = config_.playerMaxHealth,
    };
    syncSnapshot();
}

void GameModel::pause()
{
    if (phase_ != GamePhase::playing) {
        return;
    }

    phase_ = GamePhase::paused;
    syncSnapshot();
}

void GameModel::resume()
{
    if (phase_ != GamePhase::paused) {
        return;
    }

    phase_ = GamePhase::playing;
    syncSnapshot();
}

void GameModel::tick(float deltaSeconds)
{
    if (phase_ != GamePhase::playing) {
        syncSnapshot();
        return;
    }

    if (deltaSeconds <= 0.0F) {
        syncSnapshot();
        return;
    }

    elapsedSeconds_ += deltaSeconds;
    for (Player& player : players_) {
        player.fireCooldownRemaining = std::max(0.0F, player.fireCooldownRemaining - deltaSeconds);
    }

    updatePlayers(deltaSeconds);
    updateSpawning(deltaSeconds);
    updatePlayerOneAutoFire();
    updateEnemies(deltaSeconds);
    updateProjectiles(deltaSeconds);
    resolveCollisions();
    syncSnapshot();
}

void GameModel::setPlayerInput(PlayerId id, const PlayerInput& input)
{
    inputs_[playerIndex(id)] = input;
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
    Player* player = playerById(id);
    if (player == nullptr) {
        return;
    }

    player->position = clampToArena(position, player->radius, config_.arenaWidth, config_.arenaHeight);
    syncSnapshot();
}

void GameModel::updatePlayers(float deltaSeconds)
{
    for (Player& player : players_) {
        const PlayerInput& input = inputs_[playerIndex(player.id)];
        const Vec2 desiredDirection = normalized({input.moveX, input.moveY});
        player.position = clampToArena(
            player.position + desiredDirection * (player.moveSpeed * deltaSeconds),
            player.radius,
            config_.arenaWidth,
            config_.arenaHeight);
    }

    Player& playerTwo = players_[playerIndex(PlayerId::two)];
    const PlayerInput& playerTwoInput = inputs_[playerIndex(PlayerId::two)];
    if (lengthSquared(playerTwoInput.aimDirection) > kEpsilon) {
        playerTwo.aimDirection = normalized(playerTwoInput.aimDirection);
    }

    if (playerTwoInput.firing && playerTwo.fireCooldownRemaining <= kEpsilon) {
        spawnProjectile(playerTwo);
        playerTwo.fireCooldownRemaining = config_.playerFireCooldown;
    }
}

void GameModel::updatePlayerOneAutoFire()
{
    Player& playerOne = players_[playerIndex(PlayerId::one)];
    if (!playerOne.alive || playerOne.fireCooldownRemaining > kEpsilon) {
        return;
    }

    const Enemy* target = nearestLivingEnemy(playerOne.position);
    if (target == nullptr) {
        return;
    }

    playerOne.aimDirection = normalized(target->position - playerOne.position);
    if (lengthSquared(playerOne.aimDirection) <= kEpsilon) {
        return;
    }

    spawnProjectile(playerOne);
    playerOne.fireCooldownRemaining = config_.playerOneAutoFireCooldown;
}

void GameModel::updateProjectiles(float deltaSeconds)
{
    for (Projectile& projectile : projectiles_) {
        projectile.position += projectile.velocity * deltaSeconds;
        projectile.lifetimeRemaining -= deltaSeconds;
        projectile.alive = projectile.lifetimeRemaining > 0.0F;
    }

    projectiles_.erase(
        std::remove_if(projectiles_.begin(), projectiles_.end(), [](const Projectile& projectile) {
            return !projectile.alive;
        }),
        projectiles_.end());
}

void GameModel::updateSpawning(float deltaSeconds)
{
    enemySpawnCooldownRemaining_ -= deltaSeconds;
    while (enemySpawnCooldownRemaining_ <= 0.0F) {
        spawnEnemy();
        const float nextInterval = std::max(
            config_.minimumEnemySpawnInterval,
            config_.initialEnemySpawnDelay - elapsedSeconds_ * config_.enemySpawnIntervalReductionPerSecond);
        enemySpawnCooldownRemaining_ += nextInterval;
    }
}

void GameModel::updateEnemies(float deltaSeconds)
{
    for (Enemy& enemy : enemies_) {
        enemy.contactCooldownRemaining = std::max(0.0F, enemy.contactCooldownRemaining - deltaSeconds);
        enemy.fireCooldownRemaining = std::max(0.0F, enemy.fireCooldownRemaining - deltaSeconds);

        Player* target = nearestLivingPlayer(enemy.position);
        if (target == nullptr) {
            continue;
        }

        const Vec2 direction = normalized(target->position - enemy.position);
        enemy.position = clampToArena(
            enemy.position + direction * (enemy.moveSpeed * deltaSeconds),
            enemy.radius,
            config_.arenaWidth,
            config_.arenaHeight);

        if (enemy.type == EnemyType::ranged && enemy.fireCooldownRemaining <= kEpsilon) {
            spawnEnemyProjectile(enemy, target->id);
            enemy.fireCooldownRemaining = config_.rangedFireCooldown;
        }
    }
}

void GameModel::spawnProjectile(Player& player)
{
    const Vec2 spawnOffset = player.aimDirection * (player.radius + config_.projectileRadius + 2.0F);
    projectiles_.push_back(Projectile {
        .id = nextProjectileId_++,
        .faction = ProjectileFaction::player,
        .position = player.position + spawnOffset,
        .velocity = player.aimDirection * config_.projectileSpeed,
        .radius = config_.projectileRadius,
        .lifetimeRemaining = config_.projectileLifetime,
        .damage = config_.projectileDamage,
    });
}

void GameModel::spawnEnemy()
{
    const EnemyType type = (spawnSequence_ % 3 == 2) ? EnemyType::ranged : EnemyType::chaser;
    const float radius = config_.enemyRadius;
    Vec2 position {};
    switch (spawnSequence_ % 4) {
    case 0:
        position = {config_.arenaWidth * 0.5F, radius};
        break;
    case 1:
        position = {config_.arenaWidth - radius, config_.arenaHeight * 0.5F};
        break;
    case 2:
        position = {config_.arenaWidth * 0.5F, config_.arenaHeight - radius};
        break;
    default:
        position = {radius, config_.arenaHeight * 0.5F};
        break;
    }
    ++spawnSequence_;

    const int health = type == EnemyType::ranged ? config_.rangedHealth : config_.chaserHealth;
    enemies_.push_back(Enemy {
        .id = nextEnemyId_++,
        .type = type,
        .position = position,
        .radius = radius,
        .moveSpeed = type == EnemyType::ranged ? config_.rangedMoveSpeed : config_.chaserMoveSpeed,
        .health = health,
        .maxHealth = health,
        .fireCooldownRemaining = type == EnemyType::ranged ? config_.rangedFireCooldown : 0.0F,
    });
}

void GameModel::spawnEnemyProjectile(const Enemy& enemy, PlayerId targetId)
{
    const Player* target = playerById(targetId);
    if (target == nullptr || !target->alive) {
        return;
    }

    const Vec2 direction = normalized(target->position - enemy.position);
    if (lengthSquared(direction) <= kEpsilon) {
        return;
    }

    projectiles_.push_back(Projectile {
        .id = nextProjectileId_++,
        .faction = ProjectileFaction::enemy,
        .position = enemy.position + direction * (enemy.radius + config_.projectileRadius + 2.0F),
        .velocity = direction * config_.rangedProjectileSpeed,
        .radius = config_.projectileRadius,
        .lifetimeRemaining = config_.rangedProjectileLifetime,
        .damage = config_.contactDamage,
        .target = targetId,
    });
}

void GameModel::resolveCollisions()
{
    for (Projectile& projectile : projectiles_) {
        if (!projectile.alive) {
            continue;
        }

        if (projectile.faction == ProjectileFaction::player) {
            for (Enemy& enemy : enemies_) {
                const float collisionRadius = projectile.radius + enemy.radius;
                if (enemy.alive && lengthSquared(projectile.position - enemy.position) <= collisionRadius * collisionRadius) {
                    enemy.health -= projectile.damage;
                    enemy.alive = enemy.health > 0;
                    projectile.alive = false;
                    if (!enemy.alive) {
                        ++defeatedEnemyCount_;
                    }
                    break;
                }
            }
        } else {
            Player* target = playerById(projectile.target);
            if (target == nullptr || !target->alive) {
                projectile.alive = false;
                continue;
            }

            const float collisionRadius = projectile.radius + target->radius;
            if (lengthSquared(projectile.position - target->position) <= collisionRadius * collisionRadius) {
                target->health = std::max(0, target->health - projectile.damage);
                target->alive = target->health > 0;
                projectile.alive = false;
            }
        }
    }

    for (Enemy& enemy : enemies_) {
        Player* target = nearestLivingPlayer(enemy.position);
        if (target == nullptr) {
            continue;
        }

        const float collisionRadius = enemy.radius + target->radius;
        if (enemy.alive && enemy.contactCooldownRemaining <= kEpsilon
            && lengthSquared(enemy.position - target->position) <= collisionRadius * collisionRadius) {
            target->health = std::max(0, target->health - config_.contactDamage);
            target->alive = target->health > 0;
            enemy.contactCooldownRemaining = config_.enemyContactCooldown;
        }
    }

    enemies_.erase(
        std::remove_if(enemies_.begin(), enemies_.end(), [](const Enemy& enemy) {
            return !enemy.alive;
        }),
        enemies_.end());
    projectiles_.erase(
        std::remove_if(projectiles_.begin(), projectiles_.end(), [](const Projectile& projectile) {
            return !projectile.alive;
        }),
        projectiles_.end());

    if (std::any_of(players_.cbegin(), players_.cend(), [](const Player& player) {
            return !player.alive;
        })) {
        phase_ = GamePhase::defeated;
    }
}

GameModel::Player* GameModel::playerById(PlayerId id)
{
    return &players_[playerIndex(id)];
}

const GameModel::Player* GameModel::playerById(PlayerId id) const
{
    return &players_[playerIndex(id)];
}

GameModel::Player* GameModel::nearestLivingPlayer(const Vec2& position)
{
    Player* nearest = nullptr;
    float nearestDistanceSquared = 0.0F;
    for (Player& player : players_) {
        if (!player.alive) {
            continue;
        }

        const float distanceSquared = lengthSquared(player.position - position);
        if (nearest == nullptr || distanceSquared < nearestDistanceSquared) {
            nearest = &player;
            nearestDistanceSquared = distanceSquared;
        }
    }
    return nearest;
}

const GameModel::Enemy* GameModel::nearestLivingEnemy(const Vec2& position) const
{
    const Enemy* nearest = nullptr;
    float nearestDistanceSquared = 0.0F;
    for (const Enemy& enemy : enemies_) {
        if (!enemy.alive) {
            continue;
        }

        const float distanceSquared = lengthSquared(enemy.position - position);
        if (nearest == nullptr || distanceSquared < nearestDistanceSquared) {
            nearest = &enemy;
            nearestDistanceSquared = distanceSquared;
        }
    }
    return nearest;
}

void GameModel::syncSnapshot()
{
    snapshot_.players.clear();
    snapshot_.players.reserve(players_.size());
    for (const Player& player : players_) {
        snapshot_.players.push_back(PlayerSnapshot {
            .id = player.id,
            .position = player.position,
            .aimDirection = player.aimDirection,
            .radius = player.radius,
            .health = player.health,
            .maxHealth = player.maxHealth,
            .alive = player.alive,
        });
    }

    snapshot_.projectiles.clear();
    snapshot_.projectiles.reserve(projectiles_.size());
    for (const Projectile& projectile : projectiles_) {
        snapshot_.projectiles.push_back(ProjectileSnapshot {
            .id = projectile.id,
            .faction = projectile.faction,
            .position = projectile.position,
            .velocity = projectile.velocity,
            .radius = projectile.radius,
            .damage = projectile.damage,
        });
    }

    snapshot_.enemies.clear();
    snapshot_.enemies.reserve(enemies_.size());
    for (const Enemy& enemy : enemies_) {
        snapshot_.enemies.push_back(EnemySnapshot {
            .id = enemy.id,
            .type = enemy.type,
            .position = enemy.position,
            .radius = enemy.radius,
            .health = enemy.health,
            .maxHealth = enemy.maxHealth,
        });
    }

    snapshot_.hud = HudSnapshot {
        .phase = phase_,
        .elapsedSeconds = elapsedSeconds_,
        .projectileCount = static_cast<int>(snapshot_.projectiles.size()),
        .enemyCount = static_cast<int>(snapshot_.enemies.size()),
        .defeatedEnemyCount = defeatedEnemyCount_,
        .playerHealth = players_[playerIndex(PlayerId::two)].health,
        .playerMaxHealth = players_[playerIndex(PlayerId::two)].maxHealth,
    };

    emit stateChanged();
}

}  // namespace shooter
