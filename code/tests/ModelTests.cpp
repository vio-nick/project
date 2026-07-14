#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

#include "model/GameModel.h"

namespace {

using shooter::GameConfig;
using shooter::GameModel;
using shooter::PlayerId;
using shooter::PlayerInput;

void require(bool condition, const std::string& message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

bool nearlyEqual(float lhs, float rhs, float epsilon = 0.05F)
{
    return std::fabs(lhs - rhs) <= epsilon;
}

void testPlayerMovementAndClamp()
{
    GameConfig config {};
    config.arenaWidth = 100.0F;
    config.arenaHeight = 80.0F;
    config.playerMoveSpeed = 60.0F;

    GameModel model(config);
    model.setPlayerInput(PlayerId::two, PlayerInput {.moveX = 1.0F});
    model.tick(1.0F);

    const auto& player = model.snapshot().players.front();
    require(
        nearlyEqual(player.position.x, config.arenaWidth - config.playerRadius),
        "P2 should clamp to the right arena boundary");
}

void testProjectileSpawnsWhenFiring()
{
    GameModel model {};
    model.setPlayerInput(PlayerId::two, PlayerInput {.firing = true, .aimDirection = {0.0F, -1.0F}});
    model.tick(0.05F);

    require(!model.snapshot().projectiles.empty(), "P2 should spawn a projectile when firing");
    require(model.snapshot().projectiles.front().velocity.y < 0.0F, "projectile should follow the current aim direction");
}

void testProjectileExpiresAfterLifetime()
{
    GameConfig config {};
    config.projectileLifetime = 0.2F;

    GameModel model(config);
    model.setPlayerInput(PlayerId::two, PlayerInput {.firing = true});
    model.tick(0.05F);
    require(!model.snapshot().projectiles.empty(), "projectile should exist immediately after firing");

    model.setPlayerInput(PlayerId::two, PlayerInput {});
    model.tick(0.3F);
    require(model.snapshot().projectiles.empty(), "projectile should be removed after its lifetime elapses");
}

void testPauseStopsTickProgress()
{
    GameModel model {};
    model.pause();
    model.tick(0.5F);

    require(model.phase() == shooter::GamePhase::paused, "model should report paused phase after pause()");
    require(nearlyEqual(model.snapshot().hud.elapsedSeconds, 0.0F), "paused model should not advance elapsed time");

    model.resume();
    model.tick(0.5F);
    require(model.phase() == shooter::GamePhase::playing, "model should return to playing after resume()");
    require(model.snapshot().hud.elapsedSeconds > 0.0F, "resumed model should advance elapsed time again");
}

void testEnemySpawnsOverTime()
{
    GameConfig config {};
    config.initialEnemySpawnDelay = 0.1F;
    config.minimumEnemySpawnInterval = 1.0F;

    GameModel model(config);
    model.tick(0.11F);

    require(model.snapshot().enemies.size() == 1, "an enemy should spawn after the configured delay");
    require(model.snapshot().hud.enemyCount == 1, "HUD should report spawned enemies");
}

void testProjectileDefeatsEnemy()
{
    GameConfig config {};
    config.arenaWidth = 100.0F;
    config.arenaHeight = 80.0F;
    config.enemyRadius = 8.0F;
    config.chaserHealth = 1;
    config.chaserMoveSpeed = 0.0F;
    config.initialEnemySpawnDelay = 0.01F;
    config.minimumEnemySpawnInterval = 5.0F;
    config.projectileSpeed = 100.0F;

    GameModel model(config);
    model.setPlayerInput(PlayerId::two, PlayerInput {.firing = true, .aimDirection = {0.0F, -1.0F}});
    model.tick(0.05F);

    require(model.snapshot().enemies.empty(), "a player projectile should remove an enemy when its health reaches zero");
    require(model.snapshot().hud.defeatedEnemyCount == 1, "HUD should count defeated enemies");
}

void testContactDamageCanDefeatPlayer()
{
    GameConfig config {};
    config.arenaWidth = 100.0F;
    config.arenaHeight = 80.0F;
    config.enemyRadius = 8.0F;
    config.chaserMoveSpeed = 110.0F;
    config.initialEnemySpawnDelay = 0.01F;
    config.minimumEnemySpawnInterval = 5.0F;
    config.playerMaxHealth = 1;
    config.contactDamage = 1;

    GameModel model(config);
    model.tick(0.1F);

    require(!model.snapshot().players.front().alive, "contact damage should reduce the player to zero health");
    require(model.phase() == shooter::GamePhase::defeated, "zero player health should enter the defeated phase");
}

}  // namespace

int main()
{
    const struct {
        const char* name;
        void (*fn)();
    } tests[] = {
        {"p2_movement_and_clamp", testPlayerMovementAndClamp},
        {"p2_projectile_spawns_when_firing", testProjectileSpawnsWhenFiring},
        {"projectile_expires_after_lifetime", testProjectileExpiresAfterLifetime},
        {"pause_stops_tick_progress", testPauseStopsTickProgress},
        {"enemy_spawns_over_time", testEnemySpawnsOverTime},
        {"projectile_defeats_enemy", testProjectileDefeatsEnemy},
        {"contact_damage_can_defeat_player", testContactDamageCanDefeatPlayer},
    };

    int passed = 0;
    for (const auto& test : tests) {
        try {
            test.fn();
            ++passed;
            std::cout << "[PASS] " << test.name << '\n';
        } catch (const std::exception& ex) {
            std::cerr << "[FAIL] " << test.name << ": " << ex.what() << '\n';
            return 1;
        }
    }

    std::cout << "Passed " << passed << " model tests.\n";
    return 0;
}
