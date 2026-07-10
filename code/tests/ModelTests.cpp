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

void disableSpawnRandomness(GameConfig& config)
{
    config.spawnIntervalJitterRatio = 0.0F;
    config.randomizeEnemySpawnPosition = false;
    config.bossSpawnDelayJitter = 0.0F;
    config.randomizeBossSpawnPosition = false;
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

void testDefaultArenaLayoutCreatesObstacles()
{
    GameConfig config {};
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;

    GameModel model(config);
    require(model.snapshot().obstacles.size() == 4U, "default arena should expose four obstacle snapshots");

    const auto& firstObstacle = model.snapshot().obstacles.front();
    require(nearlyEqual(firstObstacle.center.x, config.arenaWidth * 0.22F), "top-left cover x position should match the default layout");
    require(nearlyEqual(firstObstacle.center.y, config.arenaHeight * 0.22F), "top-left cover y position should match the default layout");
}

void testPlayerMovementStopsAtObstacle()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.playerMoveSpeed = 140.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {60.0F, 80.0F});
    model.setPlayerInput(PlayerId::one, PlayerInput {.moveX = 1.0F});
    model.tick(1.0F);

    const auto& player = model.snapshot().players.front();
    require(
        player.position.x <= 97.1F,
        "player should be blocked by the top-left cover instead of walking through it, actual x=" + std::to_string(player.position.x));
    require(nearlyEqual(player.position.y, 80.0F), "horizontal collision with cover should not pull the player off the lane");
}

void testObstacleBlocksProjectilesBeforeTheyReachEnemies()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.enableSecondPlayer = true;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;
    config.projectileSpeed = 320.0F;
    config.playerFireCooldown = 0.25F;
    config.warriorMoveSpeed = 0.0F;

    GameModel model(config);
    model.setPlayerHealth(PlayerId::one, 0);
    model.setPlayerPosition(PlayerId::two, {60.0F, 80.0F});
    model.spawnEnemy({240.0F, 80.0F}, EnemyKind::warrior);
    model.setPlayerInput(PlayerId::two, PlayerInput {.firing = true, .aimDirection = {1.0F, 0.0F}});

    for (int i = 0; i < 6; ++i) {
        model.tick(0.05F);
    }

    model.setPlayerInput(PlayerId::two, PlayerInput {});
    model.tick(0.5F);

    require(model.snapshot().enemies.size() == 1U, "enemy behind cover should still be alive after the projectile hits the obstacle");
    require(model.snapshot().enemies.front().health == config.warriorHealth, "cover should block the projectile before it can damage the enemy");
    require(model.snapshot().projectiles.empty(), "projectile should be consumed by the obstacle instead of lingering");
}

void testRepeatedProjectilesCanBreakObstacle()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.obstacleMaxHealth = 7;
    config.projectileObstacleDamage = 1;
    config.enableSecondPlayer = true;
    config.playerMoveSpeed = 0.0F;
    config.playerFireCooldown = 0.05F;
    config.projectileSpeed = 320.0F;
    config.projectileLifetime = 2.4F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;
    config.warriorMoveSpeed = 0.0F;

    GameModel model(config);
    model.setPlayerHealth(PlayerId::one, 0);
    model.setPlayerPosition(PlayerId::two, {60.0F, 80.0F});
    model.spawnEnemy({240.0F, 80.0F}, EnemyKind::warrior);
    model.setPlayerInput(PlayerId::two, PlayerInput {.firing = true, .aimDirection = {1.0F, 0.0F}});

    for (int i = 0; i < 150; ++i) {
        model.tick(0.05F);
    }

    const int remainingObstacleHealth = model.snapshot().obstacles.empty() ? -1 : model.snapshot().obstacles.front().health;
    require(
        model.snapshot().obstacles.size() < 4U,
        "repeated projectile pressure should eventually break at least the blocking cover, obstacle count="
            + std::to_string(model.snapshot().obstacles.size())
            + ", first obstacle health="
            + std::to_string(remainingObstacleHealth)
            + ", enemy count="
            + std::to_string(model.snapshot().enemies.size())
            + ", projectile count="
            + std::to_string(model.snapshot().projectiles.size()));
    require(model.snapshot().enemies.empty(), "once the wall breaks, later shots should be able to kill the enemy behind it");
}

void testBossDoesNotFireThroughCoverWithoutLineOfSight()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.enableSecondPlayer = true;
    config.playerMoveSpeed = 0.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossMoveSpeed = 0.0F;
    config.bossProjectileCooldown = 0.0F;
    config.bossChargeCooldown = 999.0F;
    config.bossStompCooldown = 999.0F;

    GameModel model(config);
    model.setPlayerHealth(PlayerId::one, 0);
    model.setPlayerPosition(PlayerId::two, {240.0F, 80.0F});
    model.spawnEnemy({60.0F, 80.0F}, EnemyKind::boss);

    for (int i = 0; i < 10; ++i) {
        model.tick(0.05F);
    }

    const auto bossIt = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
        return enemy.kind == EnemyKind::boss;
    });
    const auto playerIt = std::find_if(model.snapshot().players.begin(), model.snapshot().players.end(), [](const auto& player) {
        return player.id == PlayerId::two;
    });
    require(
        model.snapshot().projectiles.empty(),
        "boss should not fire through cover when the player is hidden, actual projectile count="
            + std::to_string(model.snapshot().projectiles.size())
            + ", enemy count="
            + std::to_string(model.snapshot().enemies.size())
            + ", obstacle count="
            + std::to_string(model.snapshot().obstacles.size())
            + ", boss x="
            + std::to_string(bossIt != model.snapshot().enemies.end() ? bossIt->position.x : -1.0F)
            + ", player x="
            + std::to_string(playerIt != model.snapshot().players.end() ? playerIt->position.x : -1.0F));
}

void testBossDoesNotChargeThroughCoverWithoutLineOfSight()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.enableSecondPlayer = true;
    config.playerMoveSpeed = 0.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossMoveSpeed = 0.0F;
    config.bossProjectileCooldown = 999.0F;
    config.bossChargeCooldown = 0.0F;
    config.bossStompCooldown = 999.0F;

    GameModel model(config);
    model.setPlayerHealth(PlayerId::one, 0);
    model.setPlayerPosition(PlayerId::two, {210.0F, 80.0F});
    model.spawnEnemy({60.0F, 80.0F}, EnemyKind::boss);
    model.tick(0.05F);

    const auto bossIt = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
        return enemy.kind == EnemyKind::boss;
    });
    require(bossIt != model.snapshot().enemies.end(), "boss should exist for charge line-of-sight test");
    require(!bossIt->charging, "boss should not start a charge through cover without line of sight");
}

void testBossChargeCanBreakObstacle()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.obstacleMaxHealth = 8;
    config.bossChargeObstacleDamage = 4;
    config.enableSecondPlayer = true;
    config.playerMoveSpeed = 0.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossMoveSpeed = 0.0F;
    config.bossProjectileCooldown = 999.0F;
    config.bossChargeCooldown = 0.8F;
    config.bossChargeDuration = 0.22F;
    config.bossBlindChargeChance = 1.0F;
    config.bossBlindChargeDelay = 0.0F;
    config.bossStompCooldown = 999.0F;

    GameModel model(config);
    model.setPlayerHealth(PlayerId::one, 0);
    model.setPlayerPosition(PlayerId::two, {240.0F, 80.0F});
    model.spawnEnemy({60.0F, 80.0F}, EnemyKind::boss);

    for (int i = 0; i < 160; ++i) {
        model.tick(0.05F);
    }

    const auto bossIt = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
        return enemy.kind == EnemyKind::boss;
    });
    require(
        model.snapshot().obstacles.size() < 4U,
        "repeated boss charges should be able to break a blocking wall, obstacle count="
            + std::to_string(model.snapshot().obstacles.size())
            + ", boss x="
            + std::to_string(bossIt != model.snapshot().enemies.end() ? bossIt->position.x : -1.0F)
            + ", boss charging="
            + std::to_string(bossIt != model.snapshot().enemies.end() ? static_cast<int>(bossIt->charging) : -1));
}

void testWarriorNavigatesAroundCoverTowardPlayer()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.enableSecondPlayer = true;
    config.playerMoveSpeed = 0.0F;
    config.warriorMoveSpeed = 90.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;

    GameModel model(config);
    model.setPlayerHealth(PlayerId::one, 0);
    model.setPlayerPosition(PlayerId::two, {250.0F, 80.0F});
    model.spawnEnemy({60.0F, 80.0F}, EnemyKind::warrior);

    const auto initialEnemy = model.snapshot().enemies.front();
    const auto survivorIt = std::find_if(model.snapshot().players.begin(), model.snapshot().players.end(), [](const auto& player) {
        return player.id == PlayerId::two;
    });
    require(survivorIt != model.snapshot().players.end(), "warrior navigation test expects player two to exist");
    const float initialDistance = shooter::distance(initialEnemy.position, survivorIt->position);

    for (int i = 0; i < 80; ++i) {
        model.tick(0.05F);
    }

    require(
        model.snapshot().enemies.size() == 1U,
        "warrior navigation test expects the enemy to stay alive, actual enemy count="
            + std::to_string(model.snapshot().enemies.size())
            + ", phase="
            + std::to_string(static_cast<int>(model.phase())));
    const auto& enemy = model.snapshot().enemies.front();
    const auto survivorAfter = std::find_if(model.snapshot().players.begin(), model.snapshot().players.end(), [](const auto& player) {
        return player.id == PlayerId::two;
    });
    require(survivorAfter != model.snapshot().players.end(), "warrior navigation test expects player two to remain available");
    const float finalDistance = shooter::distance(enemy.position, survivorAfter->position);
    require(
        enemy.position.x > 95.0F || enemy.position.y > 118.0F,
        "warrior should make visible routing progress around the top-left cover, actual position=("
            + std::to_string(enemy.position.x)
            + ", "
            + std::to_string(enemy.position.y)
            + ")");
    require(
        finalDistance < initialDistance - 35.0F,
        "warrior should make clear pursuit progress after routing around cover, final distance="
            + std::to_string(finalDistance)
            + ", initial distance="
            + std::to_string(initialDistance));
}

void testBossNavigatesAroundCoverWithoutStalling()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.enableSecondPlayer = true;
    config.playerMoveSpeed = 0.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossMoveSpeed = 88.0F;
    config.bossRadius = 30.0F;
    config.bossProjectileCooldown = 999.0F;
    config.bossChargeCooldown = 999.0F;
    config.bossStompCooldown = 999.0F;

    GameModel model(config);
    model.setPlayerHealth(PlayerId::one, 0);
    model.setPlayerPosition(PlayerId::two, {280.0F, 100.0F});
    model.spawnEnemy({60.0F, 80.0F}, EnemyKind::boss);

    const auto bossBefore = model.snapshot().enemies.front();
    const auto survivorIt = std::find_if(model.snapshot().players.begin(), model.snapshot().players.end(), [](const auto& player) {
        return player.id == PlayerId::two;
    });
    require(survivorIt != model.snapshot().players.end(), "boss navigation test expects player two to exist");
    const float initialDistance = shooter::distance(bossBefore.position, survivorIt->position);

    for (int i = 0; i < 120; ++i) {
        model.tick(0.05F);
    }

    const auto bossIt = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
        return enemy.kind == EnemyKind::boss;
    });
    require(bossIt != model.snapshot().enemies.end(), "boss navigation test expects the boss to remain alive");
    const auto survivorAfter = std::find_if(model.snapshot().players.begin(), model.snapshot().players.end(), [](const auto& player) {
        return player.id == PlayerId::two;
    });
    require(survivorAfter != model.snapshot().players.end(), "boss navigation test expects player two to remain available");
    const float finalDistance = shooter::distance(bossIt->position, survivorAfter->position);
    require(
        bossIt->position.x > 75.0F || bossIt->position.y > 95.0F,
        "boss should keep some routing progress around the top-left cover instead of freezing, actual position=("
            + std::to_string(bossIt->position.x)
            + ", "
            + std::to_string(bossIt->position.y)
            + ")");
    require(
        finalDistance < initialDistance - 15.0F,
        "boss should still make limited pursuit progress after encountering cover, final distance="
            + std::to_string(finalDistance)
            + ", initial distance="
            + std::to_string(initialDistance));
}

void testBossKeepsSearchingAroundObstacleCorner()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.enableSecondPlayer = true;
    config.playerMoveSpeed = 0.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossMoveSpeed = 88.0F;
    config.bossRadius = 30.0F;
    config.bossProjectileCooldown = 999.0F;
    config.bossChargeCooldown = 999.0F;
    config.bossStompCooldown = 999.0F;

    GameModel model(config);
    model.setPlayerHealth(PlayerId::one, 0);
    model.setPlayerPosition(PlayerId::two, {230.0F, 150.0F});
    model.spawnEnemy({70.0F, 40.0F}, EnemyKind::boss);

    const auto bossBefore = model.snapshot().enemies.front();
    const auto survivorIt = std::find_if(model.snapshot().players.begin(), model.snapshot().players.end(), [](const auto& player) {
        return player.id == PlayerId::two;
    });
    require(survivorIt != model.snapshot().players.end(), "corner search test expects player two to exist");
    const float initialDistance = shooter::distance(bossBefore.position, survivorIt->position);

    for (int i = 0; i < 120; ++i) {
        model.tick(0.05F);
    }

    const auto bossIt = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
        return enemy.kind == EnemyKind::boss;
    });
    require(bossIt != model.snapshot().enemies.end(), "corner search test expects the boss to remain alive");
    const auto survivorAfter = std::find_if(model.snapshot().players.begin(), model.snapshot().players.end(), [](const auto& player) {
        return player.id == PlayerId::two;
    });
    require(survivorAfter != model.snapshot().players.end(), "corner search test expects player two to remain available");
    const float finalDistance = shooter::distance(bossIt->position, survivorAfter->position);
    require(
        bossIt->position.y > 118.0F,
        "boss should commit to a real corner wrap instead of lingering near the obstacle face, actual position=("
            + std::to_string(bossIt->position.x)
            + ", "
            + std::to_string(bossIt->position.y)
            + ")");
    require(finalDistance < initialDistance - 45.0F, "boss should still make pursuit progress around the hidden corner");
}

void testBossSearchesWhenPlayerWaitsOnOppositeWallFace()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.enableSecondPlayer = true;
    config.playerMoveSpeed = 0.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossMoveSpeed = 88.0F;
    config.bossRadius = 30.0F;
    config.bossProjectileCooldown = 999.0F;
    config.bossChargeCooldown = 999.0F;
    config.bossStompCooldown = 999.0F;

    GameModel model(config);
    model.setPlayerHealth(PlayerId::one, 0);
    model.setPlayerPosition(PlayerId::two, {140.0F, 160.0F});
    model.spawnEnemy({60.0F, 70.0F}, EnemyKind::boss);

    const auto bossBefore = model.snapshot().enemies.front();
    const auto survivorIt = std::find_if(model.snapshot().players.begin(), model.snapshot().players.end(), [](const auto& player) {
        return player.id == PlayerId::two;
    });
    require(survivorIt != model.snapshot().players.end(), "opposite-face search test expects player two to exist");
    const float initialDistance = shooter::distance(bossBefore.position, survivorIt->position);

    for (int i = 0; i < 120; ++i) {
        model.tick(0.05F);
    }

    const auto bossIt = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
        return enemy.kind == EnemyKind::boss;
    });
    require(bossIt != model.snapshot().enemies.end(), "opposite-face search test expects the boss to remain alive");
    const auto survivorAfter = std::find_if(model.snapshot().players.begin(), model.snapshot().players.end(), [](const auto& player) {
        return player.id == PlayerId::two;
    });
    require(survivorAfter != model.snapshot().players.end(), "opposite-face search test expects player two to remain available");
    const float finalDistance = shooter::distance(bossIt->position, survivorAfter->position);
    require(
        bossIt->position.y > 112.0F,
        "boss should push around the obstacle corner instead of only sliding along the wall face, actual position=("
            + std::to_string(bossIt->position.x)
            + ", "
            + std::to_string(bossIt->position.y)
            + ")");
    require(finalDistance < initialDistance - 20.0F, "boss should reduce distance even if the hidden player stays still");
}

void testBossBlindChargeBreaksWallAndResumesPressure()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.obstacleMaxHealth = 8;
    config.bossChargeObstacleDamage = 4;
    config.enableSecondPlayer = true;
    config.playerMoveSpeed = 0.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossMoveSpeed = 52.0F;
    config.bossProjectileCooldown = 999.0F;
    config.bossChargeCooldown = 0.8F;
    config.bossChargeDuration = 0.22F;
    config.bossBlindChargeChance = 1.0F;
    config.bossBlindChargeDelay = 0.0F;
    config.bossStompCooldown = 999.0F;

    GameModel model(config);
    model.setPlayerHealth(PlayerId::one, 0);
    model.setPlayerPosition(PlayerId::two, {240.0F, 80.0F});
    model.spawnEnemy({60.0F, 80.0F}, EnemyKind::boss);

    const auto bossBefore = model.snapshot().enemies.front();
    const auto survivorIt = std::find_if(model.snapshot().players.begin(), model.snapshot().players.end(), [](const auto& player) {
        return player.id == PlayerId::two;
    });
    require(survivorIt != model.snapshot().players.end(), "blind-charge pressure test expects player two to exist");
    const float initialDistance = shooter::distance(bossBefore.position, survivorIt->position);

    for (int i = 0; i < 180; ++i) {
        model.tick(0.05F);
    }

    const auto bossIt = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
        return enemy.kind == EnemyKind::boss;
    });
    require(bossIt != model.snapshot().enemies.end(), "blind-charge pressure test expects the boss to remain alive");
    const auto survivorAfter = std::find_if(model.snapshot().players.begin(), model.snapshot().players.end(), [](const auto& player) {
        return player.id == PlayerId::two;
    });
    require(survivorAfter != model.snapshot().players.end(), "blind-charge pressure test expects player two to remain available");
    const float finalDistance = shooter::distance(bossIt->position, survivorAfter->position);
    require(
        model.snapshot().obstacles.size() < 4U,
        "boss should break at least the blocking wall after losing line of sight for long enough, obstacle count="
            + std::to_string(model.snapshot().obstacles.size()));
    require(finalDistance < initialDistance - 55.0F, "after breaking the wall, boss should resume applying pursuit pressure");
}

void testEnemyKillCreatesLevelUpPickup()
{
    GameConfig config {};
    config.arenaWidth = 160.0F;
    config.arenaHeight = 100.0F;
    config.projectileSpeed = 240.0F;
    config.projectileDamage = 2;
    config.warriorHealth = 2;
    config.playerFireCooldown = 0.05F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;
    config.experiencePickupValue = 3;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {30.0F, 50.0F});
    model.spawnEnemy({90.0F, 50.0F}, EnemyKind::warrior);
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
    disableSpawnRandomness(config);
    config.arenaWidth = 220.0F;
    config.arenaHeight = 140.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossHealth = 1;
    config.projectileDamage = 2;
    config.projectileSpeed = 300.0F;
    config.playerFireCooldown = 0.05F;
    config.bossMoveSpeed = 0.0F;
    config.bossProjectileCooldown = 999.0F;
    config.bossChargeCooldown = 999.0F;
    config.bossStompCooldown = 999.0F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {110.0F, 80.0F});
    model.tick(0.25F);

    require(model.phase() == GamePhase::boss, "survival timer should trigger boss phase");
    require(model.snapshot().hud.bossActive, "boss should appear in snapshot");

    model.setPlayerInput(PlayerId::one, PlayerInput {.firing = true});
    for (int i = 0; i < 30 && model.phase() != GamePhase::victory; ++i) {
        model.tick(0.05F);
    }

    require(model.phase() == GamePhase::victory, "single-player boss defeat should end in victory");
    require(model.snapshot().hud.winner.has_value() && model.snapshot().hud.winner.value() == PlayerId::one, "player one should be recorded as winner");
}

void testBossToFinaleTransitionAndSurvivorWin()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.enableSecondPlayer = true;
    config.arenaWidth = 240.0F;
    config.arenaHeight = 160.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossHealth = 1;
    config.projectileDamage = 10;
    config.projectileSpeed = 360.0F;
    config.playerFireCooldown = 0.05F;
    config.finalBossHealth = 4;
    config.finalBossInvulnerabilitySeconds = 0.0F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {120.0F, 90.0F});
    model.setPlayerPosition(PlayerId::two, {180.0F, 120.0F});
    model.tick(0.25F);
    require(model.phase() == GamePhase::boss, "boss should spawn before the finale can begin");

    model.setPlayerInput(PlayerId::one, PlayerInput {.firing = true, .aimDirection = {0.0F, -1.0F}});
    for (int i = 0; i < 10 && model.phase() != GamePhase::finale; ++i) {
        model.tick(0.05F);
    }

    require(model.phase() == GamePhase::finale, "defeating the boss with two living players should start the betrayal finale");

    model.setPlayerPosition(PlayerId::one, {120.0F, 80.0F});
    model.setPlayerPosition(PlayerId::two, {170.0F, 80.0F});
    model.setPlayerInput(PlayerId::one, PlayerInput {});
    model.setPlayerInput(PlayerId::two, PlayerInput {.firing = true, .aimDirection = {-1.0F, 0.0F}});

    for (int i = 0; i < 20 && model.phase() != GamePhase::victory; ++i) {
        model.tick(0.05F);
    }

    require(model.phase() == GamePhase::victory, "the finale should end once the survivor defeats the betrayal boss");
    require(model.snapshot().hud.winner.has_value() && model.snapshot().hud.winner.value() == PlayerId::two, "player two should win the finale after defeating player one");
}

void testFinalBossKeepsPlayerSizedRadius()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.enableSecondPlayer = true;
    config.arenaWidth = 240.0F;
    config.arenaHeight = 160.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossHealth = 1;
    config.projectileDamage = 10;
    config.projectileSpeed = 360.0F;
    config.playerFireCooldown = 0.05F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {120.0F, 90.0F});
    model.setPlayerPosition(PlayerId::two, {180.0F, 120.0F});
    model.tick(0.25F);
    model.setPlayerInput(PlayerId::one, PlayerInput {.firing = true, .aimDirection = {0.0F, -1.0F}});

    for (int i = 0; i < 10 && model.phase() != GamePhase::finale; ++i) {
        model.tick(0.05F);
    }

    require(model.phase() == GamePhase::finale, "player size test requires the finale phase");
    require(model.snapshot().players.size() == 2U, "finale should still have two players");

    const auto& finalBoss = model.snapshot().players[0];
    const auto& survivor = model.snapshot().players[1];
    require(finalBoss.role == shooter::PlayerRole::finalBoss, "player one should become the finale boss");
    require(nearlyEqual(finalBoss.radius, survivor.radius), "player one finale boss radius should match player two");
    require(nearlyEqual(finalBoss.radius, config.playerRadius), "finale boss should keep the normal player radius");
}

void testSupportPlayerCanLevelBeforeFinale()
{
    GameConfig config {};
    config.enableSecondPlayer = true;
    config.arenaWidth = 180.0F;
    config.arenaHeight = 120.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;
    config.experiencePickupValue = 3;
    config.warriorHealth = 1;
    config.projectileDamage = 2;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {40.0F, 60.0F});
    model.setPlayerPosition(PlayerId::two, {156.0F, 60.0F});
    model.spawnEnemy({92.0F, 60.0F}, EnemyKind::warrior);

    const int initialSupportLevel = model.snapshot().players[0].level;
    const int initialSurvivorLevel = model.snapshot().players[1].level;

    {
        const auto enemyBefore = model.snapshot().enemies.front();
        model.setPlayerInput(PlayerId::one, PlayerInput {.firing = true});
        for (int i = 0; i < 12; ++i) {
            model.tick(0.05F);
        }
        require(enemyBefore.id != 0, "support test should start with a live enemy");
    }

    require(model.snapshot().enemies.empty(), "support auto-fire should be able to defeat a nearby enemy");
    if (!model.snapshot().pickups.empty()) {
        model.setPlayerPosition(PlayerId::one, model.snapshot().pickups.front().position);
    }
    model.tick(0.02F);

    require(
        model.snapshot().players[0].level > initialSupportLevel,
        "player one should be able to level up before becoming the finale boss, actual level="
            + std::to_string(model.snapshot().players[0].level)
            + ", xp="
            + std::to_string(model.snapshot().players[0].experience)
            + ", pickups="
            + std::to_string(model.snapshot().pickups.size())
            + ", p2 level="
            + std::to_string(model.snapshot().players[1].level));
    require(
        model.snapshot().players[1].level == initialSurvivorLevel,
        "player one's pickup should no longer grant experience to player two, actual level="
            + std::to_string(model.snapshot().players[1].level)
            + ", xp="
            + std::to_string(model.snapshot().players[1].experience));
}

void testFinalBossSkillsCanPressureSurvivor()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.enableSecondPlayer = true;
    config.arenaWidth = 240.0F;
    config.arenaHeight = 160.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossHealth = 1;
    config.projectileDamage = 10;
    config.projectileSpeed = 360.0F;
    config.playerFireCooldown = 0.05F;
    config.finalBossHealth = 20;
    config.finalBossInvulnerabilitySeconds = 0.0F;
    config.playerInvulnerabilitySeconds = 0.0F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {120.0F, 90.0F});
    model.setPlayerPosition(PlayerId::two, {180.0F, 120.0F});
    model.tick(0.25F);
    model.setPlayerInput(PlayerId::one, PlayerInput {.firing = true});
    for (int i = 0; i < 10 && model.phase() != GamePhase::finale; ++i) {
        model.tick(0.05F);
    }

    require(model.phase() == GamePhase::finale, "final boss skill test requires the finale phase");
    model.setPlayerPosition(PlayerId::one, {80.0F, 80.0F});
    model.setPlayerPosition(PlayerId::two, {160.0F, 80.0F});
    model.tick(0.05F);
    const int initialHealth = model.snapshot().players[1].health;

    model.setPlayerInput(PlayerId::one, PlayerInput {.primarySkill = true});
    model.tick(0.05F);
    model.setPlayerInput(PlayerId::one, PlayerInput {});

    bool tookDamage = false;
    for (int i = 0; i < 30 && !tookDamage; ++i) {
        model.tick(0.05F);
        tookDamage = model.snapshot().players[1].health < initialHealth;
    }

    require(tookDamage, "player one's boss skills should be able to damage player two during the finale");
}

void testBossRangedAttackDamagesPlayer()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.arenaWidth = 260.0F;
    config.arenaHeight = 220.0F;
    config.playerMoveSpeed = 0.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossMoveSpeed = 0.0F;
    config.bossContactDamage = 0;
    config.bossProjectileDamage = 2;
    config.bossProjectileSpeed = 120.0F;
    config.bossProjectileCooldown = 0.4F;
    config.bossRangedAttackDistance = 80.0F;
    config.bossChargeCooldown = 999.0F;
    config.bossStompCooldown = 999.0F;
    config.playerInvulnerabilitySeconds = 0.01F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {130.0F, 180.0F});
    model.tick(0.25F);

    require(model.phase() == GamePhase::boss, "boss phase should start before ranged attack test");
    model.tick(0.45F);

    require(model.snapshot().projectiles.size() >= 3U, "boss should pressure the player with multiple hostile projectiles");
    const int initialHealth = model.snapshot().players.front().health;

    for (int i = 0; i < 20 && model.snapshot().players.front().health == initialHealth; ++i) {
        model.tick(0.05F);
    }

    require(model.snapshot().players.front().health < initialHealth, "boss ranged burst should eventually damage the player");
}

void testBossCanTargetSupportPlayer()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.enableSecondPlayer = true;
    config.arenaWidth = 260.0F;
    config.arenaHeight = 220.0F;
    config.playerMoveSpeed = 0.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossMoveSpeed = 0.0F;
    config.bossContactDamage = 0;
    config.bossProjectileDamage = 2;
    config.bossProjectileSpeed = 120.0F;
    config.bossProjectileCooldown = 0.4F;
    config.bossRangedAttackDistance = 80.0F;
    config.bossChargeCooldown = 999.0F;
    config.bossStompCooldown = 999.0F;
    config.playerInvulnerabilitySeconds = 0.01F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {130.0F, 180.0F});
    model.setPlayerPosition(PlayerId::two, {220.0F, 180.0F});
    model.tick(0.25F);

    require(model.phase() == GamePhase::boss, "boss phase should start before support targeting test");
    model.tick(0.45F);

    const int initialSupportHealth = model.snapshot().players.front().health;
    for (int i = 0; i < 20 && model.snapshot().players.front().health == initialSupportHealth; ++i) {
        model.tick(0.05F);
    }

    require(model.snapshot().players.front().health < initialSupportHealth, "boss should be able to target and damage player one in support role");
}

void testBossSummonsTwoToThreeMinions()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.arenaWidth = 240.0F;
    config.arenaHeight = 180.0F;
    config.playerMoveSpeed = 0.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossHealth = 8;
    config.projectileDamage = 3;
    config.projectileSpeed = 1000.0F;
    config.playerFireCooldown = 0.05F;
    config.bossMoveSpeed = 0.0F;
    config.bossProjectileCooldown = 999.0F;
    config.bossChargeCooldown = 999.0F;
    config.bossStompCooldown = 999.0F;
    config.warriorHealth = 20;
    config.archerHealth = 20;
    config.mageHealth = 20;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {120.0F, 92.0F});
    model.tick(0.25F);

    require(model.phase() == GamePhase::boss, "boss phase should start before shield summon test");
    model.setPlayerInput(PlayerId::one, PlayerInput {.firing = true});

    for (int i = 0; i < 40; ++i) {
        model.tick(0.05F);
        const auto bossIt = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
            return enemy.kind == EnemyKind::boss;
        });
        if (bossIt != model.snapshot().enemies.end() && bossIt->shielded) {
            break;
        }
    }

    model.setPlayerInput(PlayerId::one, PlayerInput {});
    for (int i = 0; i < 4; ++i) {
        model.tick(0.05F);
    }

    int bossCount = 0;
    int gruntCount = 0;
    bool bossShielded = false;
    for (const auto& enemy : model.snapshot().enemies) {
        if (enemy.kind == EnemyKind::boss) {
            ++bossCount;
            bossShielded = enemy.shielded;
        } else if (enemy.kind != EnemyKind::boss) {
            ++gruntCount;
        }
    }

    require(bossCount == 1, "boss should remain alive while entering the shield summon phase");
    require(bossShielded, "boss should gain a shield when a health threshold is reached");
    require(
        gruntCount >= 3 && gruntCount <= 4,
        "boss should summon a random 3-4 minions at each shield threshold, actual grunt count="
            + std::to_string(gruntCount)
            + ", boss count="
            + std::to_string(bossCount)
            + ", shielded="
            + std::to_string(static_cast<int>(bossShielded)));
}

void testBossEnrageBoostsSizeSpeedAndDamage()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.arenaWidth = 240.0F;
    config.arenaHeight = 240.0F;
    config.playerMoveSpeed = 0.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossHealth = 10;
    config.bossMoveSpeed = 40.0F;
    config.bossContactDamage = 2;
    config.bossProjectileCooldown = 999.0F;
    config.bossChargeCooldown = 999.0F;
    config.bossStompCooldown = 999.0F;
    config.bossSummonMinCount = 0;
    config.bossSummonMaxCount = 0;
    config.projectileDamage = 5;
    config.projectileSpeed = 500.0F;
    config.playerFireCooldown = 1.0F;
    config.playerInvulnerabilitySeconds = 0.05F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {120.0F, 170.0F});
    model.tick(0.25F);

    require(model.phase() == GamePhase::boss, "boss phase should start before enrage test");

    model.setPlayerInput(PlayerId::one, PlayerInput {.firing = true});
    for (int i = 0; i < 30; ++i) {
        model.tick(0.05F);
    }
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

}

void testBossUsesMeleeAtCloseRangeWithoutOverlap()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.arenaWidth = 240.0F;
    config.arenaHeight = 180.0F;
    config.playerMoveSpeed = 0.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossMoveSpeed = 100.0F;
    config.bossProjectileCooldown = 0.05F;
    config.bossRangedAttackDistance = 80.0F;
    config.bossChargeCooldown = 999.0F;
    config.bossStompCooldown = 999.0F;
    config.playerInvulnerabilitySeconds = 0.2F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {120.0F, 60.0F});
    model.tick(0.25F);

    require(model.phase() == GamePhase::boss, "boss phase should start before melee test");
    const int initialHealth = model.snapshot().players.front().health;

    for (int i = 0; i < 10 && model.snapshot().players.front().health == initialHealth; ++i) {
        model.tick(0.05F);
    }

    require(model.snapshot().projectiles.empty(), "boss should not use ranged burst at close range");
    require(model.snapshot().players.front().health < initialHealth, "boss should deal melee contact damage at close range");

    const auto bossIt = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
        return enemy.kind == EnemyKind::boss;
    });
    require(bossIt != model.snapshot().enemies.end(), "boss should still exist after melee contact");

    const auto& player = model.snapshot().players.front();
    const float minimumDistance = bossIt->radius + player.radius - 0.05F;
    require(
        std::sqrt((bossIt->position.x - player.position.x) * (bossIt->position.x - player.position.x)
            + (bossIt->position.y - player.position.y) * (bossIt->position.y - player.position.y)) >= minimumDistance,
        "boss should be separated from the player after contact");
}

void testGruntContactDoesNotLeaveOverlap()
{
    GameConfig config {};
    config.arenaWidth = 180.0F;
    config.arenaHeight = 120.0F;
    config.playerMoveSpeed = 0.0F;
    config.warriorMoveSpeed = 140.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;
    config.playerInvulnerabilitySeconds = 0.2F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {90.0F, 60.0F});
    model.spawnEnemy({120.0F, 60.0F}, EnemyKind::warrior);

    for (int i = 0; i < 10; ++i) {
        model.tick(0.05F);
    }

    require(model.snapshot().players.front().health < config.playerMaxHealth, "grunt should damage the player on contact");
    require(model.snapshot().enemies.size() == 1U, "grunt should still be present after separating from player");

    const auto& grunt = model.snapshot().enemies.front();
    const auto& player = model.snapshot().players.front();
    const float minimumDistance = grunt.radius + player.radius - 0.05F;
    require(
        std::sqrt((grunt.position.x - player.position.x) * (grunt.position.x - player.position.x)
            + (grunt.position.y - player.position.y) * (grunt.position.y - player.position.y)) >= minimumDistance,
        "grunt should not remain overlapped with the player after contact");
}

void testMageProjectileAppliesStatusAndEffect()
{
    GameConfig config {};
    config.arenaWidth = 240.0F;
    config.arenaHeight = 180.0F;
    config.playerMoveSpeed = 0.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;
    config.mageProjectileCooldown = 0.0F;
    config.mageAttackRange = 220.0F;
    config.mageMoveSpeed = 0.0F;
    config.mageProjectileSpeed = 280.0F;
    config.playerInvulnerabilitySeconds = 0.01F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {120.0F, 120.0F});
    model.spawnEnemy({120.0F, 40.0F}, EnemyKind::mage);

    bool sawStatus = false;
    for (int i = 0; i < 20 && !sawStatus; ++i) {
        model.tick(0.05F);
        const auto& player = model.snapshot().players.front();
        sawStatus = player.slowRemaining > 0.0F || player.weakenRemaining > 0.0F || player.silenceRemaining > 0.0F;
    }

    require(sawStatus, "mage projectile should apply at least one status effect to the player");
    require(!model.snapshot().effects.empty(), "mage projectile hit should create a visible impact effect");
}

void testBossMeleeCreatesImpactEffect()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.arenaWidth = 240.0F;
    config.arenaHeight = 180.0F;
    config.playerMoveSpeed = 0.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossProjectileCooldown = 999.0F;
    config.bossMoveSpeed = 100.0F;
    config.bossChargeCooldown = 999.0F;
    config.bossStompCooldown = 999.0F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {120.0F, 60.0F});
    model.tick(0.25F);

    for (int i = 0; i < 10 && model.snapshot().effects.empty(); ++i) {
        model.tick(0.05F);
    }

    require(!model.snapshot().effects.empty(), "boss melee hit should create an impact effect");
}

void testBossIntroInvulnerabilityBlocksOpeningDamage()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.arenaWidth = 240.0F;
    config.arenaHeight = 180.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossHealth = 12;
    config.projectileDamage = 3;
    config.projectileSpeed = 340.0F;
    config.playerFireCooldown = 0.05F;
    config.bossMoveSpeed = 0.0F;
    config.bossChargeCooldown = 999.0F;
    config.bossStompCooldown = 999.0F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {120.0F, 130.0F});
    model.tick(0.25F);

    const auto bossAtSpawn = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
        return enemy.kind == EnemyKind::boss;
    });
    require(bossAtSpawn != model.snapshot().enemies.end() && bossAtSpawn->invulnerable, "boss should be invulnerable when it first appears");
    require(
        static_cast<int>(model.snapshot().projectiles.size()) >= config.bossEntranceProjectileCount / 2,
        "boss should open the fight with an entrance ring burst");

    model.setPlayerInput(PlayerId::one, PlayerInput {.firing = true});
    for (int i = 0; i < 10; ++i) {
        model.tick(0.05F);
    }

    const auto bossDuringIntro = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
        return enemy.kind == EnemyKind::boss;
    });
    require(bossDuringIntro != model.snapshot().enemies.end() && bossDuringIntro->health == config.bossHealth, "boss should ignore damage during the intro shield");

    for (int i = 0; i < 20; ++i) {
        model.tick(0.05F);
    }

    const auto bossAfterIntro = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
        return enemy.kind == EnemyKind::boss;
    });
    require(bossAfterIntro != model.snapshot().enemies.end() && bossAfterIntro->health < config.bossHealth, "boss should start taking damage after the intro shield expires");
}

void testBossHealthScalesWithPlayerLevel()
{
    GameConfig config {};
    config.arenaWidth = 220.0F;
    config.arenaHeight = 160.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;
    config.projectileDamage = 3;
    config.projectileSpeed = 300.0F;
    config.playerFireCooldown = 0.05F;
    config.warriorHealth = 2;
    config.experiencePickupValue = 3;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {30.0F, 80.0F});
    model.spawnEnemy({90.0F, 80.0F}, EnemyKind::warrior);
    model.setPlayerInput(PlayerId::one, PlayerInput {.firing = true});
    for (int i = 0; i < 12; ++i) {
        model.tick(0.05F);
    }
    require(!model.snapshot().pickups.empty(), "level scaling test should create an experience pickup");
    model.setPlayerPosition(PlayerId::one, model.snapshot().pickups.front().position);
    model.tick(0.02F);
    require(model.snapshot().players.front().level == 2, "player should level up before the boss spawns");

    model.spawnEnemy({110.0F, 34.0F}, EnemyKind::boss);
    const auto bossIt = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
        return enemy.kind == EnemyKind::boss;
    });
    require(bossIt != model.snapshot().enemies.end(), "boss should spawn for level scaling test");
    require(
        bossIt->maxHealth == config.bossHealth + config.bossHealthPerAverageLevel,
        "boss health should scale with the average player level");
}

void testBossShieldBlocksDamageUntilSummonsDie()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.arenaWidth = 260.0F;
    config.arenaHeight = 220.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossHealth = 8;
    config.projectileDamage = 3;
    config.projectileSpeed = 1000.0F;
    config.playerFireCooldown = 0.05F;
    config.bossMoveSpeed = 0.0F;
    config.bossProjectileCooldown = 999.0F;
    config.bossChargeCooldown = 999.0F;
    config.bossStompCooldown = 999.0F;
    config.bossSummonMinCount = 1;
    config.bossSummonMaxCount = 1;
    config.warriorHealth = 1;
    config.archerHealth = 1;
    config.mageHealth = 1;
    config.warriorMoveSpeed = 0.0F;
    config.archerMoveSpeed = 0.0F;
    config.mageMoveSpeed = 0.0F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {130.0F, 180.0F});
    model.tick(0.25F);
    model.setPlayerInput(PlayerId::one, PlayerInput {.firing = true});

    int shieldedHealth = -1;
    for (int i = 0; i < 30; ++i) {
        model.tick(0.05F);
        const auto bossIt = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
            return enemy.kind == EnemyKind::boss;
        });
        if (bossIt != model.snapshot().enemies.end() && bossIt->shielded) {
            shieldedHealth = bossIt->health;
            break;
        }
    }

    require(shieldedHealth > 0, "boss should enter a shielded summon phase at 75 percent health");

    bool sawMinions = false;
    for (int i = 0; i < 120; ++i) {
        model.tick(0.05F);
        const auto bossIt = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
            return enemy.kind == EnemyKind::boss;
        });
        const int minionCount = static_cast<int>(std::count_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
            return enemy.kind != EnemyKind::boss;
        }));
        if (minionCount > 0) {
            sawMinions = true;
        }
        if (bossIt != model.snapshot().enemies.end() && bossIt->shielded && sawMinions) {
            require(bossIt->health == shieldedHealth, "boss health should stay pinned while the shield phase is active");
            return;
        }
    }

    require(false, "boss shield should pin health while summons are present");
}

void testBossStompCreatesAoePressure()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.arenaWidth = 240.0F;
    config.arenaHeight = 180.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossMoveSpeed = 0.0F;
    config.bossProjectileCooldown = 999.0F;
    config.bossChargeCooldown = 999.0F;
    config.bossStompCooldown = 0.0F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {120.0F, 86.0F});
    model.tick(0.25F);
    model.tick(0.05F);

    require(model.snapshot().players.front().health < config.playerMaxHealth, "boss stomp should damage a nearby player");
    const bool sawStompEffect = std::any_of(model.snapshot().effects.begin(), model.snapshot().effects.end(), [](const auto& effect) {
        return effect.kind == shooter::ImpactEffectKind::bossStomp;
    });
    require(sawStompEffect, "boss stomp should create a visible area effect");
}

void testBossChargeActivatesAtMidRange()
{
    GameConfig config {};
    disableSpawnRandomness(config);
    config.arenaWidth = 260.0F;
    config.arenaHeight = 220.0F;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 0.2F;
    config.bossIntroInvulnerability = 0.0F;
    config.bossEntranceProjectileCount = 0;
    config.bossProjectileCooldown = 999.0F;
    config.bossChargeCooldown = 0.0F;
    config.bossStompCooldown = 999.0F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {130.0F, 150.0F});
    model.tick(0.25F);
    model.tick(0.05F);

    const auto bossIt = std::find_if(model.snapshot().enemies.begin(), model.snapshot().enemies.end(), [](const auto& enemy) {
        return enemy.kind == EnemyKind::boss;
    });
    require(bossIt != model.snapshot().enemies.end() && bossIt->charging, "boss should enter a charge state at mid range");
}

}  // namespace

int main()
{
    const struct {
        const char* name;
        void (*fn)();
    } tests[] = {
        {"movement_and_clamp", testPlayerMovementAndClamp},
        {"default_arena_layout_creates_obstacles", testDefaultArenaLayoutCreatesObstacles},
        {"player_movement_stops_at_obstacle", testPlayerMovementStopsAtObstacle},
        {"obstacle_blocks_projectiles_before_they_reach_enemies", testObstacleBlocksProjectilesBeforeTheyReachEnemies},
        {"repeated_projectiles_can_break_obstacle", testRepeatedProjectilesCanBreakObstacle},
        {"boss_does_not_fire_through_cover_without_line_of_sight", testBossDoesNotFireThroughCoverWithoutLineOfSight},
        {"boss_does_not_charge_through_cover_without_line_of_sight", testBossDoesNotChargeThroughCoverWithoutLineOfSight},
        {"boss_charge_can_break_obstacle", testBossChargeCanBreakObstacle},
        {"warrior_navigates_around_cover_toward_player", testWarriorNavigatesAroundCoverTowardPlayer},
        {"boss_navigates_around_cover_without_stalling", testBossNavigatesAroundCoverWithoutStalling},
        {"boss_keeps_searching_around_obstacle_corner", testBossKeepsSearchingAroundObstacleCorner},
        {"boss_searches_when_player_waits_on_opposite_wall_face", testBossSearchesWhenPlayerWaitsOnOppositeWallFace},
        {"boss_blind_charge_breaks_wall_and_resumes_pressure", testBossBlindChargeBreaksWallAndResumesPressure},
        {"enemy_kill_creates_level_up_pickup", testEnemyKillCreatesLevelUpPickup},
        {"boss_phase_and_single_player_victory", testBossPhaseAndSinglePlayerVictory},
        {"boss_to_finale_transition_and_survivor_win", testBossToFinaleTransitionAndSurvivorWin},
        {"final_boss_keeps_player_sized_radius", testFinalBossKeepsPlayerSizedRadius},
        {"support_player_can_level_before_finale", testSupportPlayerCanLevelBeforeFinale},
        {"final_boss_skills_can_pressure_survivor", testFinalBossSkillsCanPressureSurvivor},
        {"boss_ranged_attack_damages_player", testBossRangedAttackDamagesPlayer},
        {"boss_can_target_support_player", testBossCanTargetSupportPlayer},
        {"boss_summons_two_to_three_minions", testBossSummonsTwoToThreeMinions},
        {"boss_enrage_boosts_size_speed_and_damage", testBossEnrageBoostsSizeSpeedAndDamage},
        {"boss_uses_melee_at_close_range_without_overlap", testBossUsesMeleeAtCloseRangeWithoutOverlap},
        {"grunt_contact_does_not_leave_overlap", testGruntContactDoesNotLeaveOverlap},
        {"mage_projectile_applies_status_and_effect", testMageProjectileAppliesStatusAndEffect},
        {"boss_melee_creates_impact_effect", testBossMeleeCreatesImpactEffect},
        {"boss_intro_invulnerability_blocks_opening_damage", testBossIntroInvulnerabilityBlocksOpeningDamage},
        {"boss_health_scales_with_player_level", testBossHealthScalesWithPlayerLevel},
        {"boss_shield_blocks_damage_until_summons_die", testBossShieldBlocksDamageUntilSummonsDie},
        {"boss_stomp_creates_aoe_pressure", testBossStompCreatesAoePressure},
        {"boss_charge_activates_at_mid_range", testBossChargeActivatesAtMidRange},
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
