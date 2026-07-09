#include <algorithm>
#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

#include "model/GameModel.h"

namespace {

using shooter::EnemyKind;
using shooter::GameConfig;
using shooter::GameModel;
using shooter::GamePhase;
using shooter::PlayerId;
using shooter::PlayerInput;
using shooter::Vec2;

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
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;

    GameModel model(config);
    model.setPlayerInput(PlayerId::one, PlayerInput {.moveX = 1.0F});
    model.tick(1.0F);

    const auto& afterMove = model.snapshot().players.front();
    require(
        nearlyEqual(afterMove.position.x, 85.0F),
        "player should move right before touching the arena boundary, actual x=" + std::to_string(afterMove.position.x));

    model.tick(1.0F);
    const auto& afterClamp = model.snapshot().players.front();
    require(
        nearlyEqual(afterClamp.position.x, config.arenaWidth - config.playerRadius),
        "player must remain inside arena, actual x=" + std::to_string(afterClamp.position.x));
}

void testEnemyKillCreatesLevelUpPickup()
{
    GameConfig config {};
    config.arenaWidth = 160.0F;
    config.arenaHeight = 100.0F;
    config.projectileSpeed = 240.0F;
    config.projectileDamage = 2;
    config.enemyHealth = 2;
    config.playerFireCooldown = 0.05F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;
    config.experiencePickupValue = 3;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {30.0F, 50.0F});
    model.spawnEnemy({90.0F, 50.0F}, EnemyKind::grunt);
    model.setPlayerInput(PlayerId::one, PlayerInput {.firing = true});

    for (int i = 0; i < 10; ++i) {
        model.tick(0.05F);
    }

    require(model.snapshot().enemies.empty(), "enemy should be destroyed by projectile");
    require(model.snapshot().pickups.size() == 1U, "enemy defeat should create an experience pickup");

    model.setPlayerPosition(PlayerId::one, model.snapshot().pickups.front().position);
    model.tick(0.01F);

    const auto& player = model.snapshot().players.front();
    require(model.snapshot().pickups.empty(), "pickup should be consumed on contact");
    require(player.level == 2, "collecting the pickup should level the player up");
}

void testBossPhaseAndSinglePlayerVictory()
{
    GameConfig config {};
    config.arenaWidth = 220.0F;
    config.arenaHeight = 140.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossHealth = 1;
    config.projectileDamage = 2;
    config.projectileSpeed = 300.0F;
    config.playerFireCooldown = 0.05F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {110.0F, 80.0F});
    model.tick(0.25F);

    require(model.phase() == GamePhase::boss, "survival timer should trigger boss phase");
    require(model.snapshot().hud.bossActive, "boss should appear in snapshot");

    model.setPlayerInput(PlayerId::one, PlayerInput {.firing = true});
    for (int i = 0; i < 10 && model.phase() != GamePhase::victory; ++i) {
        model.tick(0.05F);
    }

    require(model.phase() == GamePhase::victory, "single-player boss defeat should end in victory");
    require(model.snapshot().hud.winner.has_value() && model.snapshot().hud.winner.value() == PlayerId::one, "player one should be recorded as winner");
}

void testBossToPvpTransitionAndWinner()
{
    GameConfig config {};
    config.enableSecondPlayer = true;
    config.arenaWidth = 240.0F;
    config.arenaHeight = 160.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossHealth = 1;
    config.projectileDamage = 10;
    config.projectileSpeed = 360.0F;
    config.playerFireCooldown = 0.05F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {120.0F, 90.0F});
    model.setPlayerPosition(PlayerId::two, {180.0F, 120.0F});
    model.tick(0.25F);
    require(model.phase() == GamePhase::boss, "boss should spawn before PvP can begin");

    model.setPlayerInput(PlayerId::one, PlayerInput {.firing = true});
    for (int i = 0; i < 10 && model.phase() != GamePhase::pvp; ++i) {
        model.tick(0.05F);
    }

    require(model.phase() == GamePhase::pvp, "defeating the boss with two living players should start PvP");

    model.setPlayerPosition(PlayerId::one, {120.0F, 80.0F});
    model.setPlayerPosition(PlayerId::two, {170.0F, 80.0F});
    model.setPlayerInput(PlayerId::one, PlayerInput {.firing = true});
    model.setPlayerInput(PlayerId::two, PlayerInput {});

    for (int i = 0; i < 20 && model.phase() != GamePhase::victory; ++i) {
        model.tick(0.05F);
    }

    require(model.phase() == GamePhase::victory, "PvP should end once one player is defeated");
    require(model.snapshot().hud.winner.has_value() && model.snapshot().hud.winner.value() == PlayerId::one, "player one should win the PvP round");
}

void testPvpDoesNotTimeoutBeforeDeath()
{
    GameConfig config {};
    config.enableSecondPlayer = true;
    config.arenaWidth = 240.0F;
    config.arenaHeight = 160.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossHealth = 1;
    config.projectileDamage = 10;
    config.projectileSpeed = 360.0F;
    config.playerFireCooldown = 0.05F;
    config.pvpDuration = 0.5F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {120.0F, 90.0F});
    model.setPlayerPosition(PlayerId::two, {180.0F, 120.0F});
    model.tick(0.25F);
    require(model.phase() == GamePhase::boss, "boss should spawn before PvP can begin");

    model.setPlayerInput(PlayerId::one, PlayerInput {.firing = true});
    for (int i = 0; i < 10 && model.phase() != GamePhase::pvp; ++i) {
        model.tick(0.05F);
    }

    require(model.phase() == GamePhase::pvp, "defeating the boss with two living players should start PvP");

    model.setPlayerInput(PlayerId::one, PlayerInput {});
    for (int i = 0; i < 30; ++i) {
        model.tick(0.05F);
    }

    require(model.phase() == GamePhase::pvp, "PvP should continue until a player dies instead of timing out");
}

void testBossRangedAttackDamagesPlayer()
{
    GameConfig config {};
    config.arenaWidth = 220.0F;
    config.arenaHeight = 160.0F;
    config.playerMoveSpeed = 0.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossMoveSpeed = 0.0F;
    config.bossContactDamage = 0;
    config.bossProjectileDamage = 2;
    config.bossProjectileSpeed = 120.0F;
    config.bossProjectileCooldown = 0.4F;
    config.playerInvulnerabilitySeconds = 0.01F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {110.0F, 80.0F});
    model.tick(0.25F);

    require(model.phase() == GamePhase::boss, "boss phase should start before ranged attack test");
    const int initialHealth = model.snapshot().players.front().health;

    for (int i = 0; i < 10 && model.snapshot().players.front().health == initialHealth; ++i) {
        model.tick(0.05F);
    }

    require(model.snapshot().players.front().health == initialHealth - config.bossProjectileDamage, "boss projectile should damage the player from range");
}

void testBossSummonsTwoToThreeMinions()
{
    GameConfig config {};
    config.arenaWidth = 240.0F;
    config.arenaHeight = 180.0F;
    config.playerMoveSpeed = 0.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossMoveSpeed = 0.0F;
    config.bossProjectileCooldown = 999.0F;
    config.bossSummonInterval = 0.4F;

    GameModel model(config);
    model.tick(0.25F);

    require(model.phase() == GamePhase::boss, "boss phase should start before summon test");
    model.tick(0.45F);

    int bossCount = 0;
    int gruntCount = 0;
    for (const auto& enemy : model.snapshot().enemies) {
        if (enemy.kind == EnemyKind::boss) {
            ++bossCount;
        } else if (enemy.kind == EnemyKind::grunt) {
            ++gruntCount;
        }
    }

    require(bossCount == 1, "boss should remain alive while summoning minions");
    require(gruntCount >= 2 && gruntCount <= 3, "boss should summon a random 2-3 minions every summon cycle");
}

void testBossEnrageBoostsSizeSpeedAndDamage()
{
    GameConfig config {};
    config.arenaWidth = 240.0F;
    config.arenaHeight = 240.0F;
    config.playerMoveSpeed = 0.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossHealth = 10;
    config.bossMoveSpeed = 40.0F;
    config.bossContactDamage = 2;
    config.bossProjectileCooldown = 999.0F;
    config.bossSummonInterval = 999.0F;
    config.projectileDamage = 5;
    config.projectileSpeed = 500.0F;
    config.playerFireCooldown = 1.0F;
    config.playerInvulnerabilitySeconds = 0.05F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {120.0F, 170.0F});
    model.tick(0.25F);

    require(model.phase() == GamePhase::boss, "boss phase should start before enrage test");

    model.setPlayerInput(PlayerId::one, PlayerInput {.firing = true});
    model.tick(0.05F);
    model.setPlayerInput(PlayerId::one, PlayerInput {});

    for (int i = 0; i < 10; ++i) {
        model.tick(0.05F);
    }

    const auto bossIt = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
        return enemy.kind == EnemyKind::boss;
    });
    require(bossIt != model.snapshot().enemies.end(), "boss should still exist after taking enrage threshold damage");
    require(bossIt->health == 5, "boss should drop to half health before enraging");
    require(nearlyEqual(bossIt->radius, config.bossRadius * config.bossEnragedSizeMultiplier), "boss radius should double after enraging");

    const float bossYBeforeMove = bossIt->position.y;
    model.tick(0.1F);

    const auto bossAfterMove = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
        return enemy.kind == EnemyKind::boss;
    });
    require(bossAfterMove != model.snapshot().enemies.end(), "boss should still exist after enraged movement");
    require(
        bossAfterMove->position.y - bossYBeforeMove > config.bossMoveSpeed * 0.1F * 1.8F,
        "boss should move roughly twice as fast after enraging");

    const int initialHealth = model.snapshot().players.front().health;
    for (int i = 0; i < 30 && model.snapshot().players.front().health == initialHealth; ++i) {
        model.tick(0.05F);
    }

    const int expectedDamage = static_cast<int>(std::ceil(static_cast<float>(config.bossContactDamage) * config.bossEnragedDamageMultiplier));
    require(model.snapshot().players.front().health == initialHealth - expectedDamage, "boss contact damage should scale to 1.5x after enraging");
}

}  // namespace

int main()
{
    const struct {
        const char* name;
        void (*fn)();
    } tests[] = {
        {"movement_and_clamp", testPlayerMovementAndClamp},
        {"enemy_kill_creates_level_up_pickup", testEnemyKillCreatesLevelUpPickup},
        {"boss_phase_and_single_player_victory", testBossPhaseAndSinglePlayerVictory},
        {"boss_to_pvp_transition_and_winner", testBossToPvpTransitionAndWinner},
        {"pvp_does_not_timeout_before_death", testPvpDoesNotTimeoutBeforeDeath},
        {"boss_ranged_attack_damages_player", testBossRangedAttackDamagesPlayer},
        {"boss_summons_two_to_three_minions", testBossSummonsTwoToThreeMinions},
        {"boss_enrage_boosts_size_speed_and_damage", testBossEnrageBoostsSizeSpeedAndDamage},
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
