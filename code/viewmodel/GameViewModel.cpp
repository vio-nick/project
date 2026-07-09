#include "viewmodel/GameViewModel.h"

#include <algorithm>

namespace shooter {

namespace {

Vec2 clampPosition(const Vec2& position, float radius, float width, float height)
{
    return {
        std::clamp(position.x, radius, width - radius),
        std::clamp(position.y, radius, height - radius),
    };
}

}  // namespace

GameViewModel::GameViewModel(QObject* parent)
    : QObject(parent)
{
    initializeMockState();
    syncSnapshot();
}

const GameSnapshot& GameViewModel::snapshot() const
{
    return snapshot_;
}

void GameViewModel::tick(float deltaSeconds)
{
    if (paused_ || snapshot_.hud.phase == GamePhase::victory || snapshot_.hud.phase == GamePhase::defeat) {
        return;
    }

    elapsedSeconds_ += deltaSeconds;

    if (elapsedSeconds_ >= 20.0F && snapshot_.hud.phase == GamePhase::playing) {
        snapshot_.hud.phase = GamePhase::boss;
        snapshot_.hud.bossActive = true;
        snapshot_.enemies.clear();
        snapshot_.enemies.push_back(EnemySnapshot {
            .id = 99,
            .kind = EnemyKind::boss,
            .position = {arenaWidth_ * 0.5F, 90.0F},
            .radius = 20.0F,
            .health = 12,
            .alive = true,
        });
    }

    updatePlayers(deltaSeconds);
    updateProjectiles(deltaSeconds);
    updateEnemies(deltaSeconds);
    snapshot_.hud.elapsedSeconds = elapsedSeconds_;
    snapshot_.hud.aliveEnemyCount = static_cast<int>(snapshot_.enemies.size());
    emit snapshotChanged();
}

void GameViewModel::setMovementPressed(PlayerId id, float x, float y, bool pressed)
{
    if (RuntimePlayer* player = runtimePlayer(id)) {
        player->input.moveX = pressed ? x : (player->input.moveX == x ? 0.0F : player->input.moveX);
        player->input.moveY = pressed ? y : (player->input.moveY == y ? 0.0F : player->input.moveY);
    }
}

void GameViewModel::setFiring(PlayerId id, bool firing)
{
    if (RuntimePlayer* player = runtimePlayer(id)) {
        player->input.firing = firing;
    }
}

void GameViewModel::togglePause()
{
    paused_ = !paused_;
    snapshot_.hud.phase = paused_ ? GamePhase::paused : GamePhase::playing;
    emit snapshotChanged();
}

void GameViewModel::restart()
{
    paused_ = false;
    elapsedSeconds_ = 0.0F;
    nextProjectileId_ = 1;
    initializeMockState();
    syncSnapshot();
    emit snapshotChanged();
}

void GameViewModel::initializeMockState()
{
    runtimePlayers_[0].snapshot = PlayerSnapshot {
        .id = PlayerId::one,
        .position = {200.0F, 270.0F},
        .radius = 14.0F,
        .health = 10,
        .maxHealth = 10,
        .level = 1,
        .experience = 0,
        .alive = true,
    };
    runtimePlayers_[0].input = {};
    runtimePlayers_[0].fireCooldownRemaining = 0.0F;

    runtimePlayers_[1].snapshot = PlayerSnapshot {
        .id = PlayerId::two,
        .position = {760.0F, 270.0F},
        .radius = 14.0F,
        .health = 10,
        .maxHealth = 10,
        .level = 1,
        .experience = 0,
        .alive = true,
    };
    runtimePlayers_[1].input = {};
    runtimePlayers_[1].fireCooldownRemaining = 0.0F;

    snapshot_.players = {runtimePlayers_[0].snapshot, runtimePlayers_[1].snapshot};
    snapshot_.projectiles.clear();
    snapshot_.enemies = {
        EnemySnapshot {.id = 1, .kind = EnemyKind::grunt, .position = {480.0F, 120.0F}, .radius = 12.0F, .health = 2, .alive = true},
        EnemySnapshot {.id = 2, .kind = EnemyKind::grunt, .position = {560.0F, 420.0F}, .radius = 12.0F, .health = 2, .alive = true},
    };
    snapshot_.hud = HudSnapshot {
        .phase = GamePhase::playing,
        .elapsedSeconds = 0.0F,
        .phaseSecondsRemaining = 0.0F,
        .aliveEnemyCount = static_cast<int>(snapshot_.enemies.size()),
        .bossActive = false,
        .winner = std::nullopt,
    };
}

GameViewModel::RuntimePlayer* GameViewModel::runtimePlayer(PlayerId id)
{
    return id == PlayerId::one ? &runtimePlayers_[0] : &runtimePlayers_[1];
}

const GameViewModel::RuntimePlayer* GameViewModel::runtimePlayer(PlayerId id) const
{
    return id == PlayerId::one ? &runtimePlayers_[0] : &runtimePlayers_[1];
}

void GameViewModel::updatePlayers(float deltaSeconds)
{
    constexpr float moveSpeed = 220.0F;

    for (RuntimePlayer& player : runtimePlayers_) {
        player.fireCooldownRemaining = std::max(0.0F, player.fireCooldownRemaining - deltaSeconds);
        player.snapshot.position.x += player.input.moveX * moveSpeed * deltaSeconds;
        player.snapshot.position.y += player.input.moveY * moveSpeed * deltaSeconds;
        player.snapshot.position = clampPosition(player.snapshot.position, player.snapshot.radius, arenaWidth_, arenaHeight_);

        if (player.input.firing && player.fireCooldownRemaining <= 0.0F) {
            const float direction = player.snapshot.id == PlayerId::one ? 1.0F : -1.0F;
            snapshot_.projectiles.push_back(ProjectileSnapshot {
                .id = nextProjectileId_++,
                .owner = player.snapshot.id,
                .position = player.snapshot.position,
                .velocity = {direction * 360.0F, 0.0F},
                .radius = 5.0F,
                .damage = 1,
            });
            player.fireCooldownRemaining = 0.25F;
        }
    }

    syncSnapshot();
}

void GameViewModel::updateProjectiles(float deltaSeconds)
{
    for (ProjectileSnapshot& projectile : snapshot_.projectiles) {
        projectile.position.x += projectile.velocity.x * deltaSeconds;
        projectile.position.y += projectile.velocity.y * deltaSeconds;
    }

    snapshot_.projectiles.erase(
        std::remove_if(
            snapshot_.projectiles.begin(),
            snapshot_.projectiles.end(),
            [this](const ProjectileSnapshot& projectile) {
                return projectile.position.x < -20.0F || projectile.position.x > arenaWidth_ + 20.0F;
            }),
        snapshot_.projectiles.end());
}

void GameViewModel::updateEnemies(float deltaSeconds)
{
    for (EnemySnapshot& enemy : snapshot_.enemies) {
        const RuntimePlayer& target = enemy.position.x < arenaWidth_ * 0.5F ? runtimePlayers_[0] : runtimePlayers_[1];
        if (target.snapshot.position.x > enemy.position.x) {
            enemy.position.x += 45.0F * deltaSeconds;
        } else {
            enemy.position.x -= 45.0F * deltaSeconds;
        }
        if (target.snapshot.position.y > enemy.position.y) {
            enemy.position.y += 45.0F * deltaSeconds;
        } else {
            enemy.position.y -= 45.0F * deltaSeconds;
        }
    }
}

void GameViewModel::syncSnapshot()
{
    snapshot_.players.clear();
    for (int index = 0; index < activePlayerCount_; ++index) {
        snapshot_.players.push_back(runtimePlayers_[index].snapshot);
    }
}

}  // namespace shooter
