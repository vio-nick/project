#include "model/GameModel.h"

#include <algorithm>

namespace shooter {

namespace {

constexpr float kEpsilon = 0.0001F;

Vec2 clampToArena(const Vec2& position, float radius, float width, float height)
{
    return {
        std::clamp(position.x, radius, width - radius),
        std::clamp(position.y, radius, height - radius),
    };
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

void GameModel::addObserver(GameModelObserver* observer)
{
    if (observer == nullptr) {
        return;
    }

    if (std::find(observers_.begin(), observers_.end(), observer) != observers_.end()) {
        return;
    }

    observers_.push_back(observer);
}

void GameModel::removeObserver(GameModelObserver* observer)
{
    observers_.erase(
        std::remove(observers_.begin(), observers_.end(), observer),
        observers_.end());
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
    input_ = PlayerInput {};
    projectiles_.clear();
    enemies_.clear();
    player_ = Player {
        .id = PlayerId::two,
        .position = {config_.arenaWidth * 0.5F, config_.arenaHeight * 0.5F},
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
    player_.fireCooldownRemaining = std::max(0.0F, player_.fireCooldownRemaining - deltaSeconds);

    updatePlayer(deltaSeconds);
    updateSpawning(deltaSeconds);
    updateEnemies(deltaSeconds);
    updateProjectiles(deltaSeconds);
    resolveCollisions();
    syncSnapshot();
}

void GameModel::setPlayerInput(PlayerId id, const PlayerInput& input)
{
    if (id != PlayerId::two) {
        return;
    }

    input_ = input;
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
    if (id != PlayerId::two) {
        return;
    }

    player_.position = clampToArena(position, player_.radius, config_.arenaWidth, config_.arenaHeight);
    syncSnapshot();
}

void GameModel::updatePlayer(float deltaSeconds)
{
    const Vec2 desiredDirection = normalized({input_.moveX, input_.moveY});
    player_.position = clampToArena(
        player_.position + desiredDirection * (player_.moveSpeed * deltaSeconds),
        player_.radius,
        config_.arenaWidth,
        config_.arenaHeight);

    if (lengthSquared(input_.aimDirection) > kEpsilon) {
        player_.aimDirection = normalized(input_.aimDirection);
    }

    if (input_.firing && player_.fireCooldownRemaining <= kEpsilon) {
        spawnProjectile();
        player_.fireCooldownRemaining = config_.playerFireCooldown;
    }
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

        const Vec2 direction = normalized(player_.position - enemy.position);
        enemy.position = clampToArena(
            enemy.position + direction * (enemy.moveSpeed * deltaSeconds),
            enemy.radius,
            config_.arenaWidth,
            config_.arenaHeight);

        if (enemy.type == EnemyType::ranged && enemy.fireCooldownRemaining <= kEpsilon) {
            spawnEnemyProjectile(enemy);
            enemy.fireCooldownRemaining = config_.rangedFireCooldown;
        }
    }
}

void GameModel::spawnProjectile()
{
    const Vec2 spawnOffset = player_.aimDirection * (player_.radius + config_.projectileRadius + 2.0F);
    projectiles_.push_back(Projectile {
        .id = nextProjectileId_++,
        .faction = ProjectileFaction::player,
        .position = player_.position + spawnOffset,
        .velocity = player_.aimDirection * config_.projectileSpeed,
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

void GameModel::spawnEnemyProjectile(const Enemy& enemy)
{
    const Vec2 direction = normalized(player_.position - enemy.position);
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
            const float collisionRadius = projectile.radius + player_.radius;
            if (player_.alive && lengthSquared(projectile.position - player_.position) <= collisionRadius * collisionRadius) {
                player_.health = std::max(0, player_.health - projectile.damage);
                player_.alive = player_.health > 0;
                projectile.alive = false;
            }
        }
    }

    for (Enemy& enemy : enemies_) {
        const float collisionRadius = enemy.radius + player_.radius;
        if (enemy.alive && player_.alive && enemy.contactCooldownRemaining <= kEpsilon
            && lengthSquared(enemy.position - player_.position) <= collisionRadius * collisionRadius) {
            player_.health = std::max(0, player_.health - config_.contactDamage);
            player_.alive = player_.health > 0;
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

    if (!player_.alive) {
        phase_ = GamePhase::defeated;
    }
}

void GameModel::syncSnapshot()
{
    snapshot_.players = {PlayerSnapshot {
        .id = player_.id,
        .position = player_.position,
        .aimDirection = player_.aimDirection,
        .radius = player_.radius,
        .health = player_.health,
        .maxHealth = player_.maxHealth,
        .alive = player_.alive,
    }};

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
        .playerHealth = player_.health,
        .playerMaxHealth = player_.maxHealth,
    };

    notifyObservers();
}

void GameModel::notifyObservers()
{
    for (GameModelObserver* observer : observers_) {
        if (observer != nullptr) {
            observer->onModelChanged();
        }
    }
}

}  // namespace shooter
