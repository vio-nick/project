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
    input_ = PlayerInput {};
    projectiles_.clear();
    player_ = Player {
        .id = PlayerId::two,
        .position = {config_.arenaWidth * 0.5F, config_.arenaHeight * 0.5F},
        .aimDirection = {1.0F, 0.0F},
        .radius = config_.playerRadius,
        .moveSpeed = config_.playerMoveSpeed,
    };
    syncSnapshot();
}

void GameModel::pause()
{
    if (phase_ == GamePhase::paused) {
        return;
    }

    phase_ = GamePhase::paused;
    syncSnapshot();
}

void GameModel::resume()
{
    if (phase_ == GamePhase::playing) {
        return;
    }

    phase_ = GamePhase::playing;
    syncSnapshot();
}

void GameModel::tick(float deltaSeconds)
{
    if (phase_ == GamePhase::paused) {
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
    updateProjectiles(deltaSeconds);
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

void GameModel::spawnProjectile()
{
    const Vec2 spawnOffset = player_.aimDirection * (player_.radius + config_.projectileRadius + 2.0F);
    projectiles_.push_back(Projectile {
        .id = nextProjectileId_++,
        .owner = PlayerId::two,
        .position = player_.position + spawnOffset,
        .velocity = player_.aimDirection * config_.projectileSpeed,
        .radius = config_.projectileRadius,
        .lifetimeRemaining = config_.projectileLifetime,
        .damage = config_.projectileDamage,
    });
}

void GameModel::syncSnapshot()
{
    snapshot_.players = {PlayerSnapshot {
        .id = player_.id,
        .position = player_.position,
        .aimDirection = player_.aimDirection,
        .radius = player_.radius,
        .alive = player_.alive,
    }};

    snapshot_.projectiles.clear();
    snapshot_.projectiles.reserve(projectiles_.size());
    for (const Projectile& projectile : projectiles_) {
        snapshot_.projectiles.push_back(ProjectileSnapshot {
            .id = projectile.id,
            .owner = projectile.owner,
            .position = projectile.position,
            .velocity = projectile.velocity,
            .radius = projectile.radius,
            .damage = projectile.damage,
        });
    }

    snapshot_.hud = HudSnapshot {
        .phase = phase_,
        .elapsedSeconds = elapsedSeconds_,
        .projectileCount = static_cast<int>(snapshot_.projectiles.size()),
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
