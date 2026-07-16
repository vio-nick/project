#include <algorithm>
#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

#include "model/GameModel.h"

namespace {

using shooter::GameConfig;
using shooter::GameModel;
using shooter::BossAbility;
using shooter::GameStage;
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

const shooter::PlayerSnapshot& playerSnapshot(const shooter::GameSnapshot& snapshot, PlayerId id)
{
    const auto player = std::find_if(snapshot.players.cbegin(), snapshot.players.cend(), [id](const shooter::PlayerSnapshot& value) {
        return value.id == id;
    });
    require(player != snapshot.players.cend(), "expected player snapshot was not found");
    return *player;
}

const shooter::ObstacleSnapshot& obstacleSnapshot(const shooter::GameSnapshot& snapshot, int id)
{
    const auto obstacle = std::find_if(snapshot.obstacles.cbegin(), snapshot.obstacles.cend(), [id](const shooter::ObstacleSnapshot& value) {
        return value.id == id;
    });
    require(obstacle != snapshot.obstacles.cend(), "expected obstacle snapshot was not found");
    return *obstacle;
}

GameConfig experienceTestConfig()
{
    GameConfig config {};
    config.arenaWidth = 100.0F;
    config.arenaHeight = 80.0F;
    config.playerRadius = 5.0F;
    config.enemyRadius = 5.0F;
    config.chaserHealth = 1;
    config.rangedHealth = 1;
    config.chaserMoveSpeed = 0.0F;
    config.rangedMoveSpeed = 0.0F;
    config.contactDamage = 0;
    config.initialEnemySpawnDelay = 0.01F;
    config.minimumEnemySpawnInterval = 0.5F;
    config.randomEnemySpawnPositions = false;
    config.projectileSpeed = 400.0F;
    config.playerFireCooldown = 0.2F;
    config.playerOneAutoFireCooldown = 100.0F;
    return config;
}

void defeatSpawnAndCollect(GameModel& model, PlayerInput input, shooter::Vec2 orbPosition)
{
    model.setPlayerPosition(PlayerId::two, {50.0F, 40.0F});
    model.setPlayerInput(PlayerId::two, input);
    model.tick(0.07F);
    require(model.snapshot().experienceOrbs.size() == 1, "defeated enemy should leave one experience orb");

    model.setPlayerPosition(PlayerId::two, orbPosition);
    model.setPlayerInput(PlayerId::two, PlayerInput {});
    model.tick(0.01F);
    require(model.snapshot().experienceOrbs.empty(), "P2 should collect the nearby experience orb");
}

void earnFirstP2Upgrade(GameModel& model)
{
    defeatSpawnAndCollect(model, PlayerInput {.firing = true, .aimDirection = {0.0F, -1.0F}}, {50.0F, 5.0F});
    model.tick(0.42F);
    defeatSpawnAndCollect(model, PlayerInput {.firing = true, .aimDirection = {1.0F, 0.0F}}, {95.0F, 40.0F});
    model.tick(0.42F);
    defeatSpawnAndCollect(model, PlayerInput {.firing = true, .aimDirection = {0.0F, 1.0F}}, {50.0F, 75.0F});
}

GameConfig finalBattleTestConfig()
{
    GameConfig config {};
    config.arenaWidth = 100.0F;
    config.arenaHeight = 80.0F;
    config.initialEnemySpawnDelay = 10.0F;
    config.bossAppearSeconds = 0.01F;
    config.bossHealth = 2;
    config.bossMoveSpeed = 0.0F;
    config.bossContactDamage = 0;
    config.bossFireCooldown = 100.0F;
    config.playerOneAutoFireCooldown = 100.0F;
    config.finalBossContactDamage = 0;
    return config;
}

void enterFinalBattle(GameModel& model)
{
    model.setPlayerPosition(PlayerId::one, {14.0F, 66.0F});
    model.setPlayerPosition(PlayerId::two, {50.0F, 40.0F});
    model.tick(0.01F);
    model.setPlayerInput(PlayerId::two, PlayerInput {.firing = true, .aimDirection = {0.0F, -1.0F}});
    model.tick(0.05F);
    model.setPlayerInput(PlayerId::two, PlayerInput {});
    require(model.phase() == shooter::GamePhase::finalDialogue, "defeating the cooperative boss should show the betrayal dialogue first");
    for (int line = 0; line < model.snapshot().hud.finalDialogueLineCount; ++line) {
        require(model.snapshot().hud.finalDialogueLine == line, "each dialogue confirmation should reveal exactly one line");
        model.continueFinalDialogue();
    }
    require(model.phase() == shooter::GamePhase::finalBattle, "confirming the dialogue should start the final battle");
}

// 验证 P2 移动后会被限制在竞技场边界内，不会越界。
void testPlayerMovementAndClamp()
{
    GameConfig config {};
    config.arenaWidth = 100.0F;
    config.arenaHeight = 80.0F;
    config.playerMoveSpeed = 60.0F;
    config.initialEnemySpawnDelay = 10.0F;

    GameModel model(config);
    model.setPlayerInput(PlayerId::two, PlayerInput {.moveX = 1.0F});
    model.tick(1.0F);

    const auto& player = playerSnapshot(model.snapshot(), PlayerId::two);
    require(
        nearlyEqual(player.position.x, config.arenaWidth - config.playerRadius),
        "P2 should clamp to the right arena boundary");
}

// 验证 P2 开火会生成沿当前瞄准方向飞行的投射物。
void testProjectileSpawnsWhenFiring()
{
    GameModel model {};
    model.setPlayerInput(PlayerId::two, PlayerInput {.firing = true, .aimDirection = {0.0F, -1.0F}});
    model.tick(0.05F);

    require(!model.snapshot().projectiles.empty(), "P2 should spawn a projectile when firing");
    require(model.snapshot().projectiles.front().velocity.y < 0.0F, "projectile should follow the current aim direction");
}

// 验证投射物超过配置的生命周期后会从场景中移除。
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

// 验证暂停阶段不会推进游戏时间，恢复后才继续更新。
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

// 验证阶段选择能从干净状态构造生存、协作 Boss 与最终 PvP 三个可玩阶段。
void testStageSelectionBuildsEachPlayableStage()
{
    GameModel model {};

    model.selectStage(GameStage::boss);
    require(model.phase() == shooter::GamePhase::bossFight, "boss selection should enter the cooperative boss phase");
    require(model.snapshot().enemies.size() == 1, "boss selection should create exactly one cooperative boss");
    require(model.snapshot().enemies.front().type == shooter::EnemyType::boss, "boss selection should create the boss enemy type");

    model.selectStage(GameStage::pvp);
    const auto& finalBoss = playerSnapshot(model.snapshot(), PlayerId::one);
    const auto& survivor = playerSnapshot(model.snapshot(), PlayerId::two);
    require(model.phase() == shooter::GamePhase::finalDialogue, "PvP selection should show the betrayal dialogue before the final battle");
    require(finalBoss.form == shooter::PlayerForm::support, "PvP dialogue should preserve P1's support form until the betrayal is revealed");
    require(finalBoss.alive && survivor.alive, "PvP selection should restore both duel participants");
    require(model.snapshot().enemies.empty(), "PvP selection should clear cooperative enemies before the duel");
    for (int line = 0; line < model.snapshot().hud.finalDialogueLineCount; ++line) {
        model.continueFinalDialogue();
    }
    require(model.phase() == shooter::GamePhase::finalBattle, "confirming the dialogue should enter the final battle phase");
    require(playerSnapshot(model.snapshot(), PlayerId::one).form == shooter::PlayerForm::finalBoss, "P1 should transform when the dialogue ends");

    model.selectStage(GameStage::survival);
    require(model.phase() == shooter::GamePhase::playing, "survival selection should return to the normal survival phase");
    require(playerSnapshot(model.snapshot(), PlayerId::one).form == shooter::PlayerForm::support, "survival selection should restore P1 support form");
    require(model.snapshot().enemies.empty(), "survival selection should start from a clean enemy list");
}

// 验证普通敌人按刷怪计时器出生，并写入场景快照。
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

// 验证开启随机出生后，敌人从竞技场边缘出现且连续位置不固定。
void testEnemiesSpawnAtRandomArenaEdges()
{
    GameConfig config {};
    config.arenaWidth = 160.0F;
    config.arenaHeight = 100.0F;
    config.enemyRadius = 8.0F;
    config.chaserMoveSpeed = 0.0F;
    config.initialEnemySpawnDelay = 0.01F;
    config.minimumEnemySpawnInterval = 0.01F;
    config.bossAppearSeconds = 10.0F;
    config.enemySpawnRandomSeed = 42U;

    GameModel model(config);
    model.tick(0.01F);
    const shooter::Vec2 firstPosition = model.snapshot().enemies.front().position;
    const bool firstOnBoundary = nearlyEqual(firstPosition.x, config.enemyRadius)
        || nearlyEqual(firstPosition.x, config.arenaWidth - config.enemyRadius)
        || nearlyEqual(firstPosition.y, config.enemyRadius)
        || nearlyEqual(firstPosition.y, config.arenaHeight - config.enemyRadius);
    require(firstOnBoundary, "random enemy should spawn on an arena edge");

    model.tick(0.01F);
    require(model.snapshot().enemies.size() == 2, "short spawn interval should create a second enemy");
    const shooter::Vec2 secondPosition = model.snapshot().enemies.back().position;
    require(shooter::lengthSquared(firstPosition - secondPosition) > 0.001F, "random enemy spawns should not reuse the fixed position sequence");

    model.restart();
    model.tick(0.01F);
    const shooter::Vec2 restartedPosition = model.snapshot().enemies.front().position;
    require(
        nearlyEqual(firstPosition.x, restartedPosition.x, 0.001F)
            && nearlyEqual(firstPosition.y, restartedPosition.y, 0.001F),
        "fixed enemy spawn seed should replay the same spawn sequence after restart");
}

// 验证玩家子弹命中敌人会造成伤害、击杀敌人并生成经验球。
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
    config.randomEnemySpawnPositions = false;

    GameModel model(config);
    model.setPlayerInput(PlayerId::two, PlayerInput {.firing = true, .aimDirection = {0.0F, -1.0F}});
    model.tick(0.05F);

    require(model.snapshot().enemies.empty(), "a player projectile should remove an enemy when its health reaches zero");
    require(model.snapshot().hud.defeatedEnemyCount == 1, "HUD should count defeated enemies");
}

// 验证协作阶段 P1 阵亡只会停止 P1 行动，不会立即判定整局失败。
void testP1DeathDoesNotDefeatGame()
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
    config.randomEnemySpawnPositions = false;

    GameModel model(config);
    model.tick(0.1F);

    require(!playerSnapshot(model.snapshot(), PlayerId::one).alive, "contact damage should reduce the targeted player to zero health");
    require(playerSnapshot(model.snapshot(), PlayerId::two).alive, "P2 should remain alive after P1 is defeated");
    require(model.phase() == shooter::GamePhase::playing, "P1 death should not end the game");
}

// 验证 P2 生命归零会进入失败阶段，作为整局失败条件。
void testP2DeathDefeatsGame()
{
    GameConfig config {};
    config.arenaWidth = 100.0F;
    config.arenaHeight = 80.0F;
    config.enemyRadius = 8.0F;
    config.chaserMoveSpeed = 0.0F;
    config.initialEnemySpawnDelay = 0.01F;
    config.minimumEnemySpawnInterval = 5.0F;
    config.playerMaxHealth = 1;
    config.contactDamage = 1;
    config.randomEnemySpawnPositions = false;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {14.0F, 66.0F});
    model.setPlayerPosition(PlayerId::two, {50.0F, 14.0F});
    model.tick(0.01F);

    require(!playerSnapshot(model.snapshot(), PlayerId::two).alive, "contact damage should reduce P2 to zero health");
    require(model.phase() == shooter::GamePhase::defeated, "P2 death must end the game");
}

// 验证两名玩家的输入和移动状态相互独立。
void testPlayersMoveIndependently()
{
    GameModel model {};
    const float initialPlayerOneX = playerSnapshot(model.snapshot(), PlayerId::one).position.x;
    const float initialPlayerTwoX = playerSnapshot(model.snapshot(), PlayerId::two).position.x;

    model.setPlayerInput(PlayerId::one, PlayerInput {.moveX = -1.0F});
    model.setPlayerInput(PlayerId::two, PlayerInput {.moveX = 1.0F});
    model.tick(0.25F);

    require(playerSnapshot(model.snapshot(), PlayerId::one).position.x < initialPlayerOneX, "P1 should move from its own input");
    require(playerSnapshot(model.snapshot(), PlayerId::two).position.x > initialPlayerTwoX, "P2 should move from its own input");
}

// 验证两个玩家重叠时会被碰撞分离，不会保留在同一位置。
void testPlayersDoNotRemainOverlapped()
{
    GameConfig config {};
    config.arenaWidth = 100.0F;
    config.arenaHeight = 80.0F;
    config.playerMoveSpeed = 0.0F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {50.0F, 40.0F});
    model.setPlayerPosition(PlayerId::two, {50.0F, 40.0F});
    model.tick(0.01F);

    const auto& playerOne = playerSnapshot(model.snapshot(), PlayerId::one);
    const auto& playerTwo = playerSnapshot(model.snapshot(), PlayerId::two);
    const float minimumDistance = playerOne.radius + playerTwo.radius;
    const float actualDistance = shooter::length(playerTwo.position - playerOne.position);
    require(actualDistance + 0.05F >= minimumDistance, "players should be pushed apart after overlapping");
}

// 验证玩家与敌人发生重叠后会被碰撞分离。
void testPlayerAndEnemyDoNotRemainOverlapped()
{
    GameConfig config {};
    config.arenaWidth = 100.0F;
    config.arenaHeight = 80.0F;
    config.playerRadius = 5.0F;
    config.enemyRadius = 5.0F;
    config.playerMoveSpeed = 0.0F;
    config.chaserMoveSpeed = 0.0F;
    config.contactDamage = 0;
    config.initialEnemySpawnDelay = 0.01F;
    config.minimumEnemySpawnInterval = 5.0F;
    config.randomEnemySpawnPositions = false;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::two, {50.0F, 5.0F});
    model.tick(0.01F);

    require(model.snapshot().enemies.size() == 1, "expected exactly one enemy for overlap resolution test");
    const auto& playerTwo = playerSnapshot(model.snapshot(), PlayerId::two);
    const auto& enemy = model.snapshot().enemies.front();
    const float minimumDistance = playerTwo.radius + enemy.radius;
    const float actualDistance = shooter::length(enemy.position - playerTwo.position);
    require(actualDistance + 0.05F >= minimumDistance, "player and enemy should be pushed apart after overlapping");
}

// 验证障碍物阻挡玩家移动，且不会让玩家停留在墙体内部。
void testPlayerMovementIsBlockedByObstacle()
{
    GameConfig config {};
    config.arenaWidth = 200.0F;
    config.arenaHeight = 160.0F;
    config.playerMoveSpeed = 160.0F;

    GameModel model(config);
    const auto& obstacle = obstacleSnapshot(model.snapshot(), 1);
    const float obstacleCenterY = obstacle.bounds.y + obstacle.bounds.height * 0.5F;
    model.setPlayerPosition(PlayerId::two, {obstacle.bounds.x - config.playerRadius - 2.0F, obstacleCenterY});
    model.setPlayerInput(PlayerId::two, PlayerInput {.moveX = 1.0F});
    model.tick(0.5F);

    const auto& playerTwo = playerSnapshot(model.snapshot(), PlayerId::two);
    require(
        playerTwo.position.x <= obstacle.bounds.x - playerTwo.radius + 0.1F,
        "player movement should stop at the obstacle boundary instead of passing through");
}

// 验证最终 Boss 冲锋同样受障碍物阻挡，不能穿墙移动。
void testFinalBossDashIsBlockedByObstacle()
{
    GameConfig config = finalBattleTestConfig();
    config.bossHealth = 1;
    config.arenaWidth = 200.0F;
    config.arenaHeight = 160.0F;
    config.finalBossRadius = 16.0F;
    config.finalBossMoveSpeed = 220.0F;
    config.finalBossDashSpeedMultiplier = 3.0F;
    config.finalBossDashDuration = 0.4F;
    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {20.0F, 120.0F});
    model.setPlayerPosition(PlayerId::two, {100.0F, 80.0F});
    model.tick(0.01F);
    model.setPlayerInput(PlayerId::two, PlayerInput {.firing = true, .aimDirection = {0.0F, -1.0F}});
    model.tick(0.05F);
    model.setPlayerInput(PlayerId::two, PlayerInput {});
    require(model.phase() == shooter::GamePhase::finalDialogue, "defeating the cooperative boss should show the betrayal dialogue first");
    for (int line = 0; line < model.snapshot().hud.finalDialogueLineCount; ++line) {
        model.continueFinalDialogue();
    }
    require(model.phase() == shooter::GamePhase::finalBattle, "confirming the dialogue should start the final battle");

    const auto& obstacle = obstacleSnapshot(model.snapshot(), 2);
    const float obstacleCenterY = obstacle.bounds.y + obstacle.bounds.height * 0.5F;
    model.setPlayerPosition(PlayerId::one, {obstacle.bounds.x - config.finalBossRadius - 3.0F, obstacleCenterY});
    model.setPlayerInput(PlayerId::one, PlayerInput {.moveX = 1.0F});
    model.activateBossAbility(BossAbility::dash);
    model.tick(0.2F);

    const auto& finalBoss = playerSnapshot(model.snapshot(), PlayerId::one);
    require(
        finalBoss.position.x <= obstacle.bounds.x - finalBoss.radius + 0.1F,
        "final boss dash should be blocked by obstacles instead of phasing through");
    const auto& damagedObstacle = obstacleSnapshot(model.snapshot(), 2);
    require(
        damagedObstacle.health == damagedObstacle.maxHealth - config.bossDashObstacleDamage,
        "final boss dash should damage the obstacle it collides with");
}

// 验证投射物命中障碍物会消失并扣除障碍物耐久。
void testProjectileHitsObstacleAndIsRemoved()
{
    GameConfig config {};
    config.arenaWidth = 200.0F;
    config.arenaHeight = 160.0F;
    config.initialEnemySpawnDelay = 10.0F;
    config.playerOneAutoFireCooldown = 100.0F;

    GameModel model(config);
    const auto& obstacle = obstacleSnapshot(model.snapshot(), 1);
    const float obstacleCenterY = obstacle.bounds.y + obstacle.bounds.height * 0.5F;
    model.setPlayerPosition(PlayerId::two, {obstacle.bounds.x - config.playerRadius - 20.0F, obstacleCenterY});
    model.setPlayerInput(PlayerId::two, PlayerInput {.firing = true, .aimDirection = {1.0F, 0.0F}});
    model.tick(0.05F);

    require(model.snapshot().projectiles.empty(), "projectile should be removed after colliding with an obstacle");
    const auto& damagedObstacle = obstacleSnapshot(model.snapshot(), 1);
    require(
        damagedObstacle.health == damagedObstacle.maxHealth - config.projectileDamage,
        "projectile collision should reduce obstacle health");
}

// 验证连续命中可摧毁障碍物，摧毁后其快照记录会被移除。
void testProjectilesCanDestroyObstacle()
{
    GameConfig config {};
    config.arenaWidth = 200.0F;
    config.arenaHeight = 160.0F;
    config.initialEnemySpawnDelay = 10.0F;
    config.playerOneAutoFireCooldown = 100.0F;
    config.playerFireCooldown = 0.0F;
    config.obstacleMaxHealth = 2;

    GameModel model(config);
    const auto& obstacle = obstacleSnapshot(model.snapshot(), 1);
    const float obstacleCenterY = obstacle.bounds.y + obstacle.bounds.height * 0.5F;
    model.setPlayerPosition(PlayerId::two, {obstacle.bounds.x - config.playerRadius - 20.0F, obstacleCenterY});
    model.setPlayerInput(PlayerId::two, PlayerInput {.firing = true, .aimDirection = {1.0F, 0.0F}});
    model.tick(0.05F);
    require(obstacleSnapshot(model.snapshot(), 1).health == 1, "first projectile should leave the obstacle with one health");

    model.tick(0.05F);
    const auto destroyedObstacle = std::find_if(
        model.snapshot().obstacles.cbegin(),
        model.snapshot().obstacles.cend(),
        [](const shooter::ObstacleSnapshot& value) {
            return value.id == 1;
        });
    require(destroyedObstacle == model.snapshot().obstacles.cend(), "destroyed obstacle should disappear from the snapshot");
}

// 验证生存阶段 P1 会自动锁定最近敌人并按支援射速开火。
void testPlayerOneAutomaticallyTargetsEnemy()
{
    GameConfig config {};
    config.initialEnemySpawnDelay = 0.01F;
    config.minimumEnemySpawnInterval = 5.0F;
    config.randomEnemySpawnPositions = false;

    GameModel model(config);
    model.tick(0.05F);

    const auto& playerOne = playerSnapshot(model.snapshot(), PlayerId::one);
    require(playerOne.aimDirection.y < 0.0F, "P1 should aim toward the spawned enemy");
    require(!model.snapshot().projectiles.empty(), "P1 should automatically fire at its target");
}

// 验证远程敌人优先选择距离最近的存活玩家作为射击目标。
void testRangedEnemyTargetsNearestPlayer()
{
    GameConfig config {};
    config.arenaWidth = 100.0F;
    config.arenaHeight = 80.0F;
    config.enemyRadius = 8.0F;
    config.chaserMoveSpeed = 0.0F;
    config.rangedMoveSpeed = 0.0F;
    config.initialEnemySpawnDelay = 0.01F;
    config.minimumEnemySpawnInterval = 0.01F;
    config.rangedFireCooldown = 0.0F;
    config.rangedProjectileSpeed = 0.0F;
    config.randomEnemySpawnPositions = false;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {14.0F, 40.0F});
    model.setPlayerPosition(PlayerId::two, {50.0F, 40.0F});
    model.tick(0.03F);

    require(playerSnapshot(model.snapshot(), PlayerId::one).health == config.playerMaxHealth, "ranged fire should not damage the farther player");
    require(playerSnapshot(model.snapshot(), PlayerId::two).health < config.playerMaxHealth, "ranged fire should target the nearest player");
}

// 验证重开会清空战斗残留并恢复两名玩家的初始位置和属性。
void testRestartRestoresBothPlayers()
{
    GameModel model {};
    model.setPlayerInput(PlayerId::one, PlayerInput {.moveX = -1.0F});
    model.setPlayerInput(PlayerId::two, PlayerInput {.moveX = 1.0F, .firing = true});
    model.tick(0.25F);
    model.restart();

    const auto& snapshot = model.snapshot();
    require(snapshot.players.size() == 2, "restart should restore both players");
    require(playerSnapshot(snapshot, PlayerId::one).alive, "restart should restore P1 health");
    require(playerSnapshot(snapshot, PlayerId::two).alive, "restart should restore P2 health");
    require(snapshot.projectiles.empty(), "restart should remove active projectiles");
}

// 验证达到生存时长阈值后会停止普通刷怪并生成唯一协作 Boss。
void testBossFightStartsAfterSurvivalTime()
{
    GameConfig config {};
    config.arenaWidth = 100.0F;
    config.arenaHeight = 80.0F;
    config.initialEnemySpawnDelay = 10.0F;
    config.bossAppearSeconds = 0.1F;
    config.bossMoveSpeed = 0.0F;
    config.bossFireCooldown = 100.0F;
    config.playerOneAutoFireCooldown = 100.0F;

    GameModel model(config);
    model.tick(0.1F);

    require(model.phase() == shooter::GamePhase::bossFight, "survival target should enter the boss fight phase");
    require(model.snapshot().enemies.size() == 1, "boss phase should spawn exactly one boss");
    require(model.snapshot().enemies.front().type == shooter::EnemyType::boss, "boss phase should expose a boss enemy");
    require(model.snapshot().enemies.front().health == config.bossHealth, "boss should use its configured health");
}

// 验证击败协作 Boss 后会自动清场并切换至最终 PvP 阶段。
void testDefeatingBossStartsFinalBattle()
{
    GameConfig config = finalBattleTestConfig();
    GameModel model(config);
    enterFinalBattle(model);

    const auto& playerOne = playerSnapshot(model.snapshot(), PlayerId::one);
    const auto& playerTwo = playerSnapshot(model.snapshot(), PlayerId::two);
    require(model.snapshot().enemies.empty(), "final battle should clear cooperative enemies");
    require(model.snapshot().projectiles.empty(), "final battle should clear cooperative projectiles");
    require(model.snapshot().experienceOrbs.empty(), "final battle should clear experience orbs");
    require(playerOne.form == shooter::PlayerForm::finalBoss && playerOne.alive, "P1 should revive as the final boss");
    require(playerOne.health == config.finalBossMaxHealth, "P1 final boss should start at full configured health");
    require(playerTwo.alive && playerTwo.health == playerTwo.maxHealth, "P2 should enter the final battle at full health");
}

// 验证最终 Boss 的扇形弹幕、冲锋和召唤技能均可触发并受冷却约束。
void testFinalBossAbilitiesAndSummonedMinions()
{
    GameConfig config = finalBattleTestConfig();
    config.finalBossMinionHealth = 1;
    GameModel model(config);
    model.activateBossAbility(BossAbility::fanBurst);
    require(model.snapshot().projectiles.empty(), "boss abilities should not activate outside the final battle");

    enterFinalBattle(model);
    model.activateBossAbility(BossAbility::fanBurst);
    const auto hostileProjectileCount = std::count_if(
        model.snapshot().projectiles.cbegin(),
        model.snapshot().projectiles.cend(),
        [](const shooter::ProjectileSnapshot& projectile) {
            return projectile.faction == shooter::ProjectileFaction::enemy;
        });
    require(hostileProjectileCount == config.finalBossFanProjectileCount, "F should create the configured fan projectile count");

    const float playerOneStartX = playerSnapshot(model.snapshot(), PlayerId::one).position.x;
    model.activateBossAbility(BossAbility::dash);
    require(playerSnapshot(model.snapshot(), PlayerId::one).isCharging, "G should expose the P1 dash state");
    model.tick(0.1F);
    require(
        playerSnapshot(model.snapshot(), PlayerId::one).position.x > playerOneStartX + config.finalBossMoveSpeed * 0.1F,
        "G dash should move P1 faster than normal movement");

    model.activateBossAbility(BossAbility::summon);
    require(model.snapshot().enemies.size() == static_cast<std::size_t>(config.finalBossSummonCount), "H should summon the configured number of minions");
    const auto minion = std::find_if(model.snapshot().enemies.cbegin(), model.snapshot().enemies.cend(), [](const shooter::EnemySnapshot& enemy) {
        return enemy.isSummoned;
    });
    require(minion != model.snapshot().enemies.cend(), "summon should expose a minion snapshot");

    model.setPlayerPosition(PlayerId::two, {minion->position.x + 30.0F, minion->position.y});
    model.setPlayerInput(PlayerId::two, PlayerInput {.firing = true, .aimDirection = {-1.0F, 0.0F}});
    model.tick(0.05F);
    require(model.snapshot().experienceOrbs.empty(), "defeated summoned minions should not drop experience");
}

// 验证 PvP 的两种结算：P2 击败 P1 Boss 获胜，P2 阵亡失败且失败优先。
void testFinalBattleVictoryAndP2Defeat()
{
    GameConfig victoryConfig = finalBattleTestConfig();
    victoryConfig.finalBossMaxHealth = 1;
    GameModel victoryModel(victoryConfig);
    enterFinalBattle(victoryModel);
    victoryModel.setPlayerInput(PlayerId::two, PlayerInput {.firing = true, .aimDirection = {-1.0F, 0.0F}});
    victoryModel.tick(0.05F);
    require(victoryModel.phase() == shooter::GamePhase::victory, "P2 should win by defeating the P1 final boss");

    GameConfig defeatConfig = finalBattleTestConfig();
    defeatConfig.playerMaxHealth = 1;
    defeatConfig.finalBossContactDamage = 1;
    GameModel defeatModel(defeatConfig);
    enterFinalBattle(defeatModel);
    const auto& finalBoss = playerSnapshot(defeatModel.snapshot(), PlayerId::one);
    defeatModel.setPlayerPosition(PlayerId::two, finalBoss.position);
    defeatModel.tick(0.01F);
    require(defeatModel.phase() == shooter::GamePhase::defeated, "P2 death should take priority during the final battle");
}

// 验证协作 Boss 会按配置产生扇形弹幕并进入蓄力冲锋状态。
void testBossSkillsCreateBurstAndCharge()
{
    GameConfig config {};
    config.arenaWidth = 200.0F;
    config.arenaHeight = 160.0F;
    config.initialEnemySpawnDelay = 10.0F;
    config.bossAppearSeconds = 0.01F;
    config.bossMoveSpeed = 20.0F;
    config.bossFireCooldown = 100.0F;
    config.bossBurstCooldown = 0.0F;
    config.bossBurstProjectileCount = 3;
    config.bossChargeCooldown = 0.0F;
    config.bossChargeDuration = 0.5F;
    config.bossChargeSpeedMultiplier = 3.0F;
    config.playerOneAutoFireCooldown = 100.0F;

    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {14.0F, 146.0F});
    model.setPlayerPosition(PlayerId::two, {100.0F, 130.0F});
    model.tick(0.01F);

    const auto enemyProjectileCount = std::count_if(
        model.snapshot().projectiles.cbegin(),
        model.snapshot().projectiles.cend(),
        [](const shooter::ProjectileSnapshot& projectile) {
            return projectile.faction == shooter::ProjectileFaction::enemy;
        });
    require(enemyProjectileCount == 3, "boss burst should create the configured number of enemy projectiles");
    require(model.snapshot().enemies.front().isCharging, "boss should expose its charge state while preparing the dash");

    model.tick(0.2F);
    require(
        model.snapshot().enemies.front().position.y > config.bossRadius + config.bossMoveSpeed * 0.5F,
        "boss charge should move faster than its normal chase speed");
}

// 验证经验球仅由 P2 拾取并推动 P2 的等级与经验进度。
void testExperienceOrbsOnlyIncreaseP2Experience()
{
    GameConfig config = experienceTestConfig();
    GameModel model(config);
    model.setPlayerPosition(PlayerId::one, {50.0F, 5.0F});
    model.setPlayerPosition(PlayerId::two, {50.0F, 40.0F});
    model.setPlayerInput(PlayerId::two, PlayerInput {.firing = true, .aimDirection = {0.0F, -1.0F}});
    model.tick(0.07F);

    require(model.snapshot().experienceOrbs.size() == 1, "enemy death should create exactly one experience orb");
    require(playerSnapshot(model.snapshot(), PlayerId::one).experience == 0, "P1 should not gain experience from contact");
    require(playerSnapshot(model.snapshot(), PlayerId::two).experience == 0, "P2 should not gain experience before collection");

    model.setPlayerPosition(PlayerId::two, {50.0F, 5.0F});
    model.setPlayerInput(PlayerId::two, PlayerInput {});
    model.tick(0.01F);

    require(model.snapshot().experienceOrbs.empty(), "P2 collection should remove the experience orb");
    require(playerSnapshot(model.snapshot(), PlayerId::two).experience == 1, "P2 should gain one experience per orb");
}

// 验证 P2 升级时只随机提升伤害、射速或移速中的一项，且不影响 P1。
void testP2UpgradeChangesExactlyOneP2Attribute()
{
    GameConfig config = experienceTestConfig();
    config.upgradeRandomSeed = 17U;
    GameModel model(config);
    earnFirstP2Upgrade(model);

    const auto& playerOne = playerSnapshot(model.snapshot(), PlayerId::one);
    const auto& playerTwo = playerSnapshot(model.snapshot(), PlayerId::two);
    require(playerTwo.level == 2, "three experience should increase P2 to level two");
    require(playerTwo.experience == 0, "level up should carry the remaining experience correctly");
    require(playerTwo.experienceToNextLevel == 5, "next P2 level should require two additional experience");
    require(playerTwo.lastUpgrade != shooter::UpgradeType::none, "P2 should record the applied upgrade");

    const int changedP2Attributes = static_cast<int>(playerTwo.projectileDamage == config.projectileDamage + 1)
        + static_cast<int>(nearlyEqual(playerTwo.fireCooldown, config.playerFireCooldown * 0.85F, 0.001F))
        + static_cast<int>(nearlyEqual(playerTwo.moveSpeed, config.playerMoveSpeed + 20.0F, 0.001F));
    require(changedP2Attributes == 1, "exactly one P2 combat attribute should change per level");
    require(playerOne.projectileDamage == config.projectileDamage, "P1 damage should stay at its base value");
    require(nearlyEqual(playerOne.fireCooldown, config.playerOneAutoFireCooldown), "P1 fire cooldown should stay at its base value");
    require(nearlyEqual(playerOne.moveSpeed, config.playerMoveSpeed), "P1 move speed should stay at its base value");
}

// 验证重开会重置 P2 成长数据，并在固定随机种子下复现相同升级结果。
void testRestartResetsP2GrowthAndFixedUpgradeSequence()
{
    GameConfig config = experienceTestConfig();
    config.upgradeRandomSeed = 101U;
    GameModel model(config);
    earnFirstP2Upgrade(model);
    const auto firstRun = playerSnapshot(model.snapshot(), PlayerId::two);

    model.restart();
    const auto& reset = playerSnapshot(model.snapshot(), PlayerId::two);
    require(model.snapshot().experienceOrbs.empty(), "restart should clear experience orbs");
    require(reset.level == 1 && reset.experience == 0 && reset.experienceToNextLevel == 3, "restart should restore P2 experience state");
    require(reset.projectileDamage == config.projectileDamage, "restart should restore P2 damage");
    require(nearlyEqual(reset.fireCooldown, config.playerFireCooldown), "restart should restore P2 fire cooldown");
    require(nearlyEqual(reset.moveSpeed, config.playerMoveSpeed), "restart should restore P2 move speed");
    require(reset.lastUpgrade == shooter::UpgradeType::none, "restart should clear the latest upgrade");

    earnFirstP2Upgrade(model);
    const auto& secondRun = playerSnapshot(model.snapshot(), PlayerId::two);
    require(secondRun.lastUpgrade == firstRun.lastUpgrade, "fixed seed should replay the same upgrade after restart");
    require(secondRun.projectileDamage == firstRun.projectileDamage, "fixed seed should replay P2 damage result");
    require(nearlyEqual(secondRun.fireCooldown, firstRun.fireCooldown), "fixed seed should replay P2 fire cooldown result");
    require(nearlyEqual(secondRun.moveSpeed, firstRun.moveSpeed), "fixed seed should replay P2 move speed result");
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
        {"stage_selection_builds_each_playable_stage", testStageSelectionBuildsEachPlayableStage},
        {"enemy_spawns_over_time", testEnemySpawnsOverTime},
        {"enemies_spawn_at_random_arena_edges", testEnemiesSpawnAtRandomArenaEdges},
        {"projectile_defeats_enemy", testProjectileDefeatsEnemy},
        {"p1_death_does_not_defeat_game", testP1DeathDoesNotDefeatGame},
        {"p2_death_defeats_game", testP2DeathDefeatsGame},
        {"players_move_independently", testPlayersMoveIndependently},
        {"players_do_not_remain_overlapped", testPlayersDoNotRemainOverlapped},
        {"player_and_enemy_do_not_remain_overlapped", testPlayerAndEnemyDoNotRemainOverlapped},
        {"player_movement_is_blocked_by_obstacle", testPlayerMovementIsBlockedByObstacle},
        {"final_boss_dash_is_blocked_by_obstacle", testFinalBossDashIsBlockedByObstacle},
        {"projectile_hits_obstacle_and_is_removed", testProjectileHitsObstacleAndIsRemoved},
        {"projectiles_can_destroy_obstacle", testProjectilesCanDestroyObstacle},
        {"player_one_automatically_targets_enemy", testPlayerOneAutomaticallyTargetsEnemy},
        {"ranged_enemy_targets_nearest_player", testRangedEnemyTargetsNearestPlayer},
        {"restart_restores_both_players", testRestartRestoresBothPlayers},
        {"boss_fight_starts_after_survival_time", testBossFightStartsAfterSurvivalTime},
        {"defeating_boss_starts_final_battle", testDefeatingBossStartsFinalBattle},
        {"final_boss_abilities_and_summoned_minions", testFinalBossAbilitiesAndSummonedMinions},
        {"final_battle_victory_and_p2_defeat", testFinalBattleVictoryAndP2Defeat},
        {"boss_skills_create_burst_and_charge", testBossSkillsCreateBurstAndCharge},
        {"experience_orbs_only_increase_p2_experience", testExperienceOrbsOnlyIncreaseP2Experience},
        {"p2_upgrade_changes_exactly_one_p2_attribute", testP2UpgradeChangesExactlyOneP2Attribute},
        {"restart_resets_p2_growth_and_fixed_upgrade_sequence", testRestartResetsP2GrowthAndFixedUpgradeSequence},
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
