#include "model/GameModel.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace shooter {

namespace {

constexpr float kEpsilon = 0.0001F;
constexpr int kFinalDialogueLineCount = 5;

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

bool segmentIntersectsRect(const Vec2& from, const Vec2& to, const Rect& rect)
{
    const Vec2 delta = to - from;
    float tMin = 0.0F;
    float tMax = 1.0F;

    auto clipAxis = [&](float start, float direction, float minValue, float maxValue) {
        if (std::fabs(direction) <= kEpsilon) {
            return start >= minValue && start <= maxValue;
        }

        const float invDirection = 1.0F / direction;
        float t1 = (minValue - start) * invDirection;
        float t2 = (maxValue - start) * invDirection;
        if (t1 > t2) {
            std::swap(t1, t2);
        }
        tMin = std::max(tMin, t1);
        tMax = std::min(tMax, t2);
        return tMin <= tMax;
    };

    if (!clipAxis(from.x, delta.x, rect.x, rect.x + rect.width)) {
        return false;
    }
    if (!clipAxis(from.y, delta.y, rect.y, rect.y + rect.height)) {
        return false;
    }

    return tMax >= 0.0F && tMin <= 1.0F;
}

Vec2 separationDirection(const Vec2& from, const Vec2& to)
{
    const Vec2 delta = to - from;
    if (lengthSquared(delta) > kEpsilon) {
        return normalized(delta);
    }

    return {1.0F, 0.0F};
}

bool containsPoint(const Rect& rect, const Vec2& point)
{
    return point.x > rect.x && point.x < rect.x + rect.width
        && point.y > rect.y && point.y < rect.y + rect.height;
}

Rect expandedByRadius(const Rect& rect, float radius)
{
    return {
        rect.x - radius,
        rect.y - radius,
        rect.width + radius * 2.0F,
        rect.height + radius * 2.0F,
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
    initialUpgradeRandomSeed_ = config_.upgradeRandomSeed.value_or(std::random_device {}());
    restart();
}

Vec2 rotated(const Vec2& direction, float radians)
{
    const float cosine = std::cos(radians);
    const float sine = std::sin(radians);
    return {
        direction.x * cosine - direction.y * sine,
        direction.x * sine + direction.y * cosine,
    };
}

void GameModel::restart()
{
    phase_ = GamePhase::playing;
    phaseBeforePause_ = GamePhase::playing;
    elapsedSeconds_ = 0.0F;
    nextProjectileId_ = 1;
    nextEnemyId_ = 1;
    nextExperienceOrbId_ = 1;
    spawnSequence_ = 0;
    defeatedEnemyCount_ = 0;
    enemySpawnCooldownRemaining_ = config_.initialEnemySpawnDelay;
    bossSpawned_ = false;
    finalDialogueLine_ = 0;
    inputs_ = {};
    projectiles_.clear();
    enemies_.clear();
    experienceOrbs_.clear();
    obstacles_.clear();
    upgradeRandomEngine_.seed(initialUpgradeRandomSeed_);
    enemySpawnRandomEngine_.seed(config_.enemySpawnRandomSeed.value_or(std::random_device {}()));
    players_[playerIndex(PlayerId::one)] = Player {
        .id = PlayerId::one,
        .position = {config_.arenaWidth * 0.42F, config_.arenaHeight * 0.5F},
        .aimDirection = {1.0F, 0.0F},
        .radius = config_.playerRadius,
        .moveSpeed = config_.playerMoveSpeed,
        .fireCooldown = config_.playerOneAutoFireCooldown,
        .projectileDamage = config_.projectileDamage,
        .health = config_.playerMaxHealth,
        .maxHealth = config_.playerMaxHealth,
        .form = PlayerForm::support,
    };
    players_[playerIndex(PlayerId::two)] = Player {
        .id = PlayerId::two,
        .position = {config_.arenaWidth * 0.58F, config_.arenaHeight * 0.5F},
        .aimDirection = {1.0F, 0.0F},
        .radius = config_.playerRadius,
        .moveSpeed = config_.playerMoveSpeed,
        .fireCooldown = config_.playerFireCooldown,
        .projectileDamage = config_.projectileDamage,
        .health = config_.playerMaxHealth,
        .maxHealth = config_.playerMaxHealth,
        .form = PlayerForm::survivor,
        .experienceToNextLevel = 3,
    };
    initializeObstacles();
    for (Player& player : players_) {
        player.position = keepCircleOutsideObstacles(player.position, player.radius);
    }
    syncSnapshot();
}

void GameModel::pause()
{
    if (phase_ != GamePhase::playing && phase_ != GamePhase::bossFight && phase_ != GamePhase::finalBattle) {
        return;
    }

    phaseBeforePause_ = phase_;
    phase_ = GamePhase::paused;
    syncSnapshot();
}

void GameModel::resume()
{
    if (phase_ != GamePhase::paused) {
        return;
    }

    phase_ = phaseBeforePause_;
    syncSnapshot();
}

void GameModel::tick(float deltaSeconds)
{
    if (phase_ != GamePhase::playing && phase_ != GamePhase::bossFight && phase_ != GamePhase::finalBattle) {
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
    updateBossPhase();
    if (phase_ == GamePhase::playing) {
        updateSpawning(deltaSeconds);
    }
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

void GameModel::activateBossAbility(BossAbility ability)
{
    if (phase_ != GamePhase::finalBattle) {
        return;
    }

    Player& boss = players_[playerIndex(PlayerId::one)];
    if (!boss.alive || boss.form != PlayerForm::finalBoss) {
        return;
    }

    switch (ability) {
    case BossAbility::fanBurst:
        if (boss.bossFanCooldownRemaining <= kEpsilon) {
            spawnFinalBossFan(boss);
            boss.bossFanCooldownRemaining = config_.finalBossFanCooldown;
        }
        break;
    case BossAbility::dash:
        if (boss.bossDashCooldownRemaining <= kEpsilon && lengthSquared(boss.aimDirection) > kEpsilon) {
            boss.bossDashDirection = boss.aimDirection;
            boss.bossDashDurationRemaining = config_.finalBossDashDuration;
            boss.bossDashCooldownRemaining = config_.finalBossDashCooldown;
        }
        break;
    case BossAbility::summon:
        if (boss.bossSummonCooldownRemaining <= kEpsilon) {
            const float spacing = boss.radius + config_.enemyRadius + 8.0F;
            for (int index = 0; index < config_.finalBossSummonCount; ++index) {
                const float offset = (static_cast<float>(index) - static_cast<float>(config_.finalBossSummonCount - 1) * 0.5F) * spacing;
                spawnSummonedMinion(clampToArena(
                    boss.position + Vec2 {-boss.aimDirection.y * offset, boss.aimDirection.x * offset}
                        - boss.aimDirection * spacing,
                    config_.enemyRadius,
                    config_.arenaWidth,
                    config_.arenaHeight));
            }
            boss.bossSummonCooldownRemaining = config_.finalBossSummonCooldown;
        }
        break;
    }

    syncSnapshot();
}

void GameModel::continueFinalDialogue()
{
    if (phase_ != GamePhase::finalDialogue) {
        return;
    }

    ++finalDialogueLine_;
    if (finalDialogueLine_ < kFinalDialogueLineCount) {
        syncSnapshot();
        return;
    }

    startFinalBattle();
    syncSnapshot();
}

void GameModel::selectStage(GameStage stage)
{
    restart();

    switch (stage) {
    case GameStage::survival:
        break;
    case GameStage::boss:
        bossSpawned_ = true;
        phase_ = GamePhase::bossFight;
        spawnBoss();
        break;
    case GameStage::pvp:
        bossSpawned_ = true;
        beginFinalBattle();
        break;
    }

    syncSnapshot();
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

    player->position = keepCircleOutsideObstacles(
        clampToArena(position, player->radius, config_.arenaWidth, config_.arenaHeight),
        player->radius);
    syncSnapshot();
}

void GameModel::updatePlayers(float deltaSeconds)
{
    for (Player& player : players_) {
        if (!player.alive) {
            continue;
        }

        const PlayerInput& input = inputs_[playerIndex(player.id)];
        if (phase_ == GamePhase::finalBattle && player.id == PlayerId::one && player.form == PlayerForm::finalBoss) {
            updateFinalBoss(player, input, deltaSeconds);
            continue;
        }

        const Vec2 desiredDirection = normalized({input.moveX, input.moveY});
        player.position = moveWithObstacleBlocking(
            player.position,
            desiredDirection * (player.moveSpeed * deltaSeconds),
            player.radius);
    }

    Player& playerTwo = players_[playerIndex(PlayerId::two)];
    const PlayerInput& playerTwoInput = inputs_[playerIndex(PlayerId::two)];
    if (lengthSquared(playerTwoInput.aimDirection) > kEpsilon) {
        playerTwo.aimDirection = normalized(playerTwoInput.aimDirection);
    }

    if (playerTwo.alive && playerTwoInput.firing && playerTwo.fireCooldownRemaining <= kEpsilon) {
        spawnProjectile(playerTwo);
        playerTwo.fireCooldownRemaining = playerTwo.fireCooldown;
    }
}

void GameModel::updateFinalBoss(Player& boss, const PlayerInput& input, float deltaSeconds)
{
    boss.contactCooldownRemaining = std::max(0.0F, boss.contactCooldownRemaining - deltaSeconds);
    boss.bossFanCooldownRemaining = std::max(0.0F, boss.bossFanCooldownRemaining - deltaSeconds);
    boss.bossDashCooldownRemaining = std::max(0.0F, boss.bossDashCooldownRemaining - deltaSeconds);
    boss.bossSummonCooldownRemaining = std::max(0.0F, boss.bossSummonCooldownRemaining - deltaSeconds);

    const Vec2 desiredDirection = normalized({input.moveX, input.moveY});
    if (lengthSquared(desiredDirection) > kEpsilon) {
        boss.aimDirection = desiredDirection;
    }

    Vec2 moveDirection = desiredDirection;
    float moveSpeed = boss.moveSpeed;
    if (boss.bossDashDurationRemaining > kEpsilon) {
        boss.bossDashDurationRemaining = std::max(0.0F, boss.bossDashDurationRemaining - deltaSeconds);
        moveDirection = boss.bossDashDirection;
        moveSpeed *= config_.finalBossDashSpeedMultiplier;
    }

    int blockedObstacleId = -1;
    boss.position = moveWithObstacleBlocking(
        boss.position,
        moveDirection * (moveSpeed * deltaSeconds),
        boss.radius,
        &blockedObstacleId);
    if (blockedObstacleId >= 0 && boss.bossDashDurationRemaining > kEpsilon) {
        damageObstacle(blockedObstacleId, config_.bossDashObstacleDamage);
        boss.bossDashDurationRemaining = 0.0F;
    }
}

void GameModel::updatePlayerOneAutoFire()
{
    Player& playerOne = players_[playerIndex(PlayerId::one)];
    if (phase_ == GamePhase::finalBattle || !playerOne.alive || playerOne.fireCooldownRemaining > kEpsilon) {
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
    playerOne.fireCooldownRemaining = playerOne.fireCooldown;
}

void GameModel::updateProjectiles(float deltaSeconds)
{
    for (Projectile& projectile : projectiles_) {
        projectile.previousPosition = projectile.position;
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

void GameModel::updateBossPhase()
{
    if (phase_ != GamePhase::playing || bossSpawned_ || elapsedSeconds_ < config_.bossAppearSeconds) {
        return;
    }

    bossSpawned_ = true;
    phase_ = GamePhase::bossFight;
    spawnBoss();
}

void GameModel::updateEnemies(float deltaSeconds)
{
    for (Enemy& enemy : enemies_) {
        enemy.contactCooldownRemaining = std::max(0.0F, enemy.contactCooldownRemaining - deltaSeconds);
        enemy.fireCooldownRemaining = std::max(0.0F, enemy.fireCooldownRemaining - deltaSeconds);
        enemy.burstCooldownRemaining = std::max(0.0F, enemy.burstCooldownRemaining - deltaSeconds);
        enemy.chargeCooldownRemaining = std::max(0.0F, enemy.chargeCooldownRemaining - deltaSeconds);

        Player* target = phase_ == GamePhase::finalBattle
            ? playerById(PlayerId::two)
            : nearestLivingPlayer(enemy.position);
        if (target == nullptr || !target->alive) {
            continue;
        }

        const Vec2 direction = normalized(target->position - enemy.position);
        Vec2 moveDirection = direction;
        float moveSpeed = enemy.moveSpeed;
        if (enemy.type == EnemyType::boss) {
            if (enemy.chargeDurationRemaining > kEpsilon) {
                enemy.chargeDurationRemaining = std::max(0.0F, enemy.chargeDurationRemaining - deltaSeconds);
                moveDirection = enemy.chargeDirection;
                moveSpeed *= config_.bossChargeSpeedMultiplier;
            } else if (enemy.chargeCooldownRemaining <= kEpsilon && lengthSquared(direction) > kEpsilon) {
                enemy.chargeDirection = direction;
                enemy.chargeDurationRemaining = config_.bossChargeDuration;
                enemy.chargeCooldownRemaining = config_.bossChargeCooldown;
            }
        }
        int blockedObstacleId = -1;
        enemy.position = moveWithObstacleBlocking(
            enemy.position,
            moveDirection * (moveSpeed * deltaSeconds),
            enemy.radius,
            &blockedObstacleId);
        if (enemy.type == EnemyType::boss && blockedObstacleId >= 0 && enemy.chargeDurationRemaining > kEpsilon) {
            damageObstacle(blockedObstacleId, config_.bossDashObstacleDamage);
            enemy.chargeDurationRemaining = 0.0F;
        }

        if (enemy.type == EnemyType::boss) {
            if (enemy.burstCooldownRemaining <= kEpsilon && lengthSquared(direction) > kEpsilon) {
                spawnBossBurst(enemy, target->id, direction);
                enemy.burstCooldownRemaining = config_.bossBurstCooldown;
            }
            if (enemy.fireCooldownRemaining <= kEpsilon && lengthSquared(direction) > kEpsilon) {
                spawnEnemyProjectile(enemy, target->id, direction);
                enemy.fireCooldownRemaining = config_.bossFireCooldown;
            }
        } else if (enemy.type == EnemyType::ranged && enemy.fireCooldownRemaining <= kEpsilon
            && lengthSquared(direction) > kEpsilon) {
            spawnEnemyProjectile(enemy, target->id, direction);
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
        .previousPosition = player.position + spawnOffset,
        .velocity = player.aimDirection * config_.projectileSpeed,
        .radius = config_.projectileRadius,
        .lifetimeRemaining = config_.projectileLifetime,
        .damage = player.projectileDamage,
    });
}

void GameModel::spawnEnemy()
{
    const EnemyType type = (spawnSequence_ % 3 == 2) ? EnemyType::ranged : EnemyType::chaser;
    const float radius = config_.enemyRadius;
    Vec2 position {};
    if (config_.randomEnemySpawnPositions) {
        std::uniform_int_distribution<int> sideDistribution(0, 3);
        std::uniform_real_distribution<float> horizontalDistribution(radius, config_.arenaWidth - radius);
        std::uniform_real_distribution<float> verticalDistribution(radius, config_.arenaHeight - radius);
        switch (sideDistribution(enemySpawnRandomEngine_)) {
        case 0:
            position = {horizontalDistribution(enemySpawnRandomEngine_), radius};
            break;
        case 1:
            position = {config_.arenaWidth - radius, verticalDistribution(enemySpawnRandomEngine_)};
            break;
        case 2:
            position = {horizontalDistribution(enemySpawnRandomEngine_), config_.arenaHeight - radius};
            break;
        default:
            position = {radius, verticalDistribution(enemySpawnRandomEngine_)};
            break;
        }
    } else {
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
        .contactDamage = config_.contactDamage,
        .projectileDamage = config_.contactDamage,
        .fireCooldownRemaining = type == EnemyType::ranged ? config_.rangedFireCooldown : 0.0F,
    });
    enemies_.back().position = keepCircleOutsideObstacles(enemies_.back().position, enemies_.back().radius);
}

void GameModel::spawnBoss()
{
    const float radius = config_.bossRadius;
    enemies_.push_back(Enemy {
        .id = nextEnemyId_++,
        .type = EnemyType::boss,
        .position = {config_.arenaWidth * 0.5F, radius},
        .radius = radius,
        .moveSpeed = config_.bossMoveSpeed,
        .health = config_.bossHealth,
        .maxHealth = config_.bossHealth,
        .contactDamage = config_.bossContactDamage,
        .projectileDamage = config_.bossProjectileDamage,
        .fireCooldownRemaining = config_.bossFireCooldown,
        .burstCooldownRemaining = config_.bossBurstCooldown,
        .chargeCooldownRemaining = config_.bossChargeCooldown,
        .dropsExperience = false,
    });
    enemies_.back().position = keepCircleOutsideObstacles(enemies_.back().position, enemies_.back().radius);
}

void GameModel::spawnSummonedMinion(const Vec2& position)
{
    enemies_.push_back(Enemy {
        .id = nextEnemyId_++,
        .type = EnemyType::chaser,
        .position = position,
        .radius = config_.enemyRadius,
        .moveSpeed = config_.finalBossMinionMoveSpeed,
        .health = config_.finalBossMinionHealth,
        .maxHealth = config_.finalBossMinionHealth,
        .contactDamage = config_.finalBossMinionContactDamage,
        .projectileDamage = config_.finalBossMinionContactDamage,
        .dropsExperience = false,
        .isSummoned = true,
    });
    enemies_.back().position = keepCircleOutsideObstacles(enemies_.back().position, enemies_.back().radius);
}

void GameModel::spawnEnemyProjectile(const Enemy& enemy, PlayerId targetId, Vec2 direction)
{
    spawnHostileProjectile(
        enemy.position,
        enemy.radius,
        enemy.projectileDamage,
        enemy.type == EnemyType::boss ? config_.bossProjectileSpeed : config_.rangedProjectileSpeed,
        targetId,
        direction);
}

void GameModel::spawnBossBurst(const Enemy& boss, PlayerId targetId, const Vec2& direction)
{
    const int projectileCount = std::max(1, config_.bossBurstProjectileCount);
    const float middleIndex = static_cast<float>(projectileCount - 1) * 0.5F;
    for (int index = 0; index < projectileCount; ++index) {
        const float angle = (static_cast<float>(index) - middleIndex) * config_.bossBurstSpreadRadians;
        spawnEnemyProjectile(boss, targetId, rotated(direction, angle));
    }
}

void GameModel::spawnHostileProjectile(
    const Vec2& position,
    float sourceRadius,
    int damage,
    float speed,
    PlayerId targetId,
    Vec2 direction)
{
    const Player* target = playerById(targetId);
    if (target == nullptr || !target->alive) {
        return;
    }

    direction = normalized(direction);
    if (lengthSquared(direction) <= kEpsilon) {
        return;
    }

    projectiles_.push_back(Projectile {
        .id = nextProjectileId_++,
        .faction = ProjectileFaction::enemy,
        .position = position + direction * (sourceRadius + config_.projectileRadius + 2.0F),
        .previousPosition = position + direction * (sourceRadius + config_.projectileRadius + 2.0F),
        .velocity = direction * speed,
        .radius = config_.projectileRadius,
        .lifetimeRemaining = config_.rangedProjectileLifetime,
        .damage = damage,
        .target = targetId,
    });
}

void GameModel::spawnFinalBossFan(Player& boss)
{
    const int projectileCount = std::max(1, config_.finalBossFanProjectileCount);
    const float middleIndex = static_cast<float>(projectileCount - 1) * 0.5F;
    for (int index = 0; index < projectileCount; ++index) {
        const float angle = (static_cast<float>(index) - middleIndex) * config_.finalBossFanSpreadRadians;
        spawnHostileProjectile(
            boss.position,
            boss.radius,
            config_.finalBossFanProjectileDamage,
            config_.finalBossFanProjectileSpeed,
            PlayerId::two,
            rotated(boss.aimDirection, angle));
    }
}

void GameModel::spawnExperienceOrb(const Vec2& position)
{
    experienceOrbs_.push_back(ExperienceOrb {
        .id = nextExperienceOrbId_++,
        .position = position,
        .radius = config_.experienceOrbRadius,
    });
}

void GameModel::collectExperienceOrbs()
{
    Player& playerTwo = players_[playerIndex(PlayerId::two)];
    if (!playerTwo.alive) {
        return;
    }

    for (ExperienceOrb& orb : experienceOrbs_) {
        const float collisionRadius = playerTwo.radius + orb.radius;
        if (orb.alive && lengthSquared(playerTwo.position - orb.position) <= collisionRadius * collisionRadius) {
            grantExperience(playerTwo, orb.experience);
            orb.alive = false;
        }
    }

    experienceOrbs_.erase(
        std::remove_if(experienceOrbs_.begin(), experienceOrbs_.end(), [](const ExperienceOrb& orb) {
            return !orb.alive;
        }),
        experienceOrbs_.end());
}

void GameModel::grantExperience(Player& player, int amount)
{
    player.experience += amount;
    while (player.experienceToNextLevel > 0 && player.experience >= player.experienceToNextLevel) {
        player.experience -= player.experienceToNextLevel;
        ++player.level;
        player.experienceToNextLevel += 2;
        applyRandomUpgrade(player);
    }
}

void GameModel::applyRandomUpgrade(Player& player)
{
    std::uniform_int_distribution<int> upgradeDistribution(0, 2);
    switch (upgradeDistribution(upgradeRandomEngine_)) {
    case 0:
        ++player.projectileDamage;
        player.lastUpgrade = UpgradeType::damage;
        break;
    case 1:
        player.fireCooldown *= 0.85F;
        player.lastUpgrade = UpgradeType::fireRate;
        break;
    default:
        player.moveSpeed += 20.0F;
        player.lastUpgrade = UpgradeType::moveSpeed;
        break;
    }
}

void GameModel::initializeObstacles()
{
    if (config_.arenaWidth < 140.0F || config_.arenaHeight < 100.0F) {
        obstacles_.clear();
        return;
    }

    const float obstacleWidth = std::min(config_.arenaWidth * 0.22F, std::max(14.0F, config_.arenaWidth * 0.14F));
    const float obstacleHeight = std::min(config_.arenaHeight * 0.24F, std::max(14.0F, config_.arenaHeight * 0.18F));
    const float insetX = std::min(config_.arenaWidth * 0.25F, std::max(obstacleWidth * 0.5F + 4.0F, config_.arenaWidth * 0.14F));
    const float insetY = std::min(config_.arenaHeight * 0.25F, std::max(obstacleHeight * 0.5F + 4.0F, config_.arenaHeight * 0.14F));
    const float rightX = config_.arenaWidth - insetX - obstacleWidth;
    const float bottomY = config_.arenaHeight - insetY - obstacleHeight;

    obstacles_ = {
        {.id = 1, .bounds = {insetX, insetY, obstacleWidth, obstacleHeight}, .health = config_.obstacleMaxHealth, .maxHealth = config_.obstacleMaxHealth},
        {.id = 2, .bounds = {rightX, insetY, obstacleWidth, obstacleHeight}, .health = config_.obstacleMaxHealth, .maxHealth = config_.obstacleMaxHealth},
        {.id = 3, .bounds = {insetX, bottomY, obstacleWidth, obstacleHeight}, .health = config_.obstacleMaxHealth, .maxHealth = config_.obstacleMaxHealth},
        {.id = 4, .bounds = {rightX, bottomY, obstacleWidth, obstacleHeight}, .health = config_.obstacleMaxHealth, .maxHealth = config_.obstacleMaxHealth},
    };
}

Vec2 GameModel::moveWithObstacleBlocking(Vec2 startPosition, Vec2 delta, float radius, int* blockedObstacleId) const
{
    if (blockedObstacleId != nullptr) {
        *blockedObstacleId = -1;
    }

    auto moveAlongAxis = [this, radius, blockedObstacleId](Vec2 position, float amount, bool horizontal) {
        if (std::fabs(amount) <= kEpsilon) {
            return position;
        }

        const Vec2 startPosition = position;
        if (horizontal) {
            position.x += amount;
        } else {
            position.y += amount;
        }
        position = clampToArena(position, radius, config_.arenaWidth, config_.arenaHeight);

        for (const Obstacle& obstacle : obstacles_) {
            if (!obstacle.alive) {
                continue;
            }

            const Rect expandedBounds = expandedByRadius(obstacle.bounds, radius);
            if (horizontal) {
                const bool overlapsVertically = startPosition.y > expandedBounds.y && startPosition.y < expandedBounds.y + expandedBounds.height;
                const bool enteredExpandedBounds = containsPoint(expandedBounds, position);
                const bool crossedFromLeft = amount > 0.0F
                    && startPosition.x <= expandedBounds.x
                    && position.x >= expandedBounds.x
                    && overlapsVertically;
                const bool crossedFromRight = amount < 0.0F
                    && startPosition.x >= expandedBounds.x + expandedBounds.width
                    && position.x <= expandedBounds.x + expandedBounds.width
                    && overlapsVertically;
                if (!(enteredExpandedBounds || crossedFromLeft || crossedFromRight)) {
                    continue;
                }

                position.x = amount > 0.0F
                    ? expandedBounds.x - 0.01F
                    : expandedBounds.x + expandedBounds.width + 0.01F;
                if (blockedObstacleId != nullptr) {
                    *blockedObstacleId = obstacle.id;
                }
            } else {
                const bool overlapsHorizontally = startPosition.x > expandedBounds.x && startPosition.x < expandedBounds.x + expandedBounds.width;
                const bool enteredExpandedBounds = containsPoint(expandedBounds, position);
                const bool crossedFromTop = amount > 0.0F
                    && startPosition.y <= expandedBounds.y
                    && position.y >= expandedBounds.y
                    && overlapsHorizontally;
                const bool crossedFromBottom = amount < 0.0F
                    && startPosition.y >= expandedBounds.y + expandedBounds.height
                    && position.y <= expandedBounds.y + expandedBounds.height
                    && overlapsHorizontally;
                if (!(enteredExpandedBounds || crossedFromTop || crossedFromBottom)) {
                    continue;
                }

                position.y = amount > 0.0F
                    ? expandedBounds.y - 0.01F
                    : expandedBounds.y + expandedBounds.height + 0.01F;
                if (blockedObstacleId != nullptr) {
                    *blockedObstacleId = obstacle.id;
                }
            }
            position = clampToArena(position, radius, config_.arenaWidth, config_.arenaHeight);
        }

        return position;
    };

    Vec2 position = moveAlongAxis(startPosition, delta.x, true);
    position = moveAlongAxis(position, delta.y, false);
    return keepCircleOutsideObstacles(position, radius);
}

Vec2 GameModel::keepCircleOutsideObstacles(Vec2 position, float radius) const
{
    for (int pass = 0; pass < 2; ++pass) {
        for (const Obstacle& obstacle : obstacles_) {
            if (!obstacle.alive) {
                continue;
            }

            const Rect expandedBounds = expandedByRadius(obstacle.bounds, radius);
            if (!containsPoint(expandedBounds, position)) {
                continue;
            }

            const float distanceToLeft = std::fabs(position.x - expandedBounds.x);
            const float distanceToRight = std::fabs(expandedBounds.x + expandedBounds.width - position.x);
            const float distanceToTop = std::fabs(position.y - expandedBounds.y);
            const float distanceToBottom = std::fabs(expandedBounds.y + expandedBounds.height - position.y);
            const float minimumDistance = std::min(std::min(distanceToLeft, distanceToRight), std::min(distanceToTop, distanceToBottom));

            if (minimumDistance == distanceToLeft) {
                position.x = expandedBounds.x - 0.01F;
            } else if (minimumDistance == distanceToRight) {
                position.x = expandedBounds.x + expandedBounds.width + 0.01F;
            } else if (minimumDistance == distanceToTop) {
                position.y = expandedBounds.y - 0.01F;
            } else {
                position.y = expandedBounds.y + expandedBounds.height + 0.01F;
            }

            position = clampToArena(position, radius, config_.arenaWidth, config_.arenaHeight);
        }
    }

    return position;
}

int GameModel::obstacleIndexById(int id) const
{
    for (std::size_t index = 0; index < obstacles_.size(); ++index) {
        if (obstacles_[index].id == id) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

bool GameModel::segmentHitsObstacle(const Vec2& from, const Vec2& to, float radius, const Obstacle& obstacle) const
{
    if (!obstacle.alive) {
        return false;
    }

    const Rect expandedBounds = expandedByRadius(obstacle.bounds, radius);
    if (containsPoint(expandedBounds, from) || containsPoint(expandedBounds, to)) {
        return true;
    }

    return segmentIntersectsRect(from, to, expandedBounds);
}

void GameModel::damageObstacle(int obstacleId, int damage)
{
    const int index = obstacleIndexById(obstacleId);
    if (index < 0) {
        return;
    }

    Obstacle& obstacle = obstacles_[static_cast<std::size_t>(index)];
    obstacle.health = std::max(0, obstacle.health - std::max(0, damage));
    obstacle.alive = obstacle.health > 0;
}

void GameModel::beginFinalBattle()
{
    Player& playerOne = players_[playerIndex(PlayerId::one)];
    Player& playerTwo = players_[playerIndex(PlayerId::two)];

    enemies_.clear();
    projectiles_.clear();
    experienceOrbs_.clear();

    playerOne.alive = true;
    playerOne.health = playerOne.maxHealth;
    playerOne.contactCooldownRemaining = 0.0F;
    playerOne.fireCooldownRemaining = 0.0F;
    playerOne.bossFanCooldownRemaining = 0.0F;
    playerOne.bossDashCooldownRemaining = 0.0F;
    playerOne.bossSummonCooldownRemaining = 0.0F;
    playerOne.bossDashDurationRemaining = 0.0F;
    playerOne.bossDashDirection = {};

    playerTwo.health = playerTwo.maxHealth;
    playerTwo.alive = true;
    playerTwo.form = PlayerForm::survivor;
    playerTwo.fireCooldownRemaining = 0.0F;

    finalDialogueLine_ = 0;
    phase_ = GamePhase::finalDialogue;
}

void GameModel::startFinalBattle()
{
    Player& playerOne = players_[playerIndex(PlayerId::one)];
    Player& playerTwo = players_[playerIndex(PlayerId::two)];

    playerOne.position = {config_.arenaWidth * 0.3F, config_.arenaHeight * 0.5F};
    playerOne.aimDirection = {1.0F, 0.0F};
    playerOne.radius = config_.finalBossRadius;
    playerOne.moveSpeed = config_.finalBossMoveSpeed;
    playerOne.health = config_.finalBossMaxHealth;
    playerOne.maxHealth = config_.finalBossMaxHealth;
    playerOne.alive = true;
    playerOne.form = PlayerForm::finalBoss;
    playerOne.contactDamage = config_.finalBossContactDamage;
    playerOne.contactCooldownRemaining = 0.0F;
    playerOne.fireCooldownRemaining = 0.0F;
    playerOne.bossFanCooldownRemaining = 0.0F;
    playerOne.bossDashCooldownRemaining = 0.0F;
    playerOne.bossSummonCooldownRemaining = 0.0F;
    playerOne.bossDashDurationRemaining = 0.0F;
    playerOne.bossDashDirection = {};

    playerTwo.position = {config_.arenaWidth * 0.7F, config_.arenaHeight * 0.5F};
    playerTwo.health = playerTwo.maxHealth;
    playerTwo.alive = true;
    playerTwo.form = PlayerForm::survivor;
    playerTwo.fireCooldownRemaining = 0.0F;
    playerOne.position = keepCircleOutsideObstacles(playerOne.position, playerOne.radius);
    playerTwo.position = keepCircleOutsideObstacles(playerTwo.position, playerTwo.radius);

    phase_ = GamePhase::finalBattle;
}

void GameModel::resolveCollisions()
{
    bool cooperativeBossDefeated = false;
    for (Projectile& projectile : projectiles_) {
        if (!projectile.alive) {
            continue;
        }

        for (const Obstacle& obstacle : obstacles_) {
            if (!obstacle.alive) {
                continue;
            }

            if (segmentHitsObstacle(projectile.previousPosition, projectile.position, projectile.radius, obstacle)) {
                damageObstacle(obstacle.id, projectile.damage);
                projectile.alive = false;
                break;
            }
        }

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
                        if (enemy.dropsExperience) {
                            spawnExperienceOrb(enemy.position);
                        }
                        if (enemy.type == EnemyType::boss) {
                            cooperativeBossDefeated = true;
                        }
                    }
                    break;
                }
            }

            if (projectile.alive && phase_ == GamePhase::finalBattle) {
                Player& finalBoss = players_[playerIndex(PlayerId::one)];
                const float collisionRadius = projectile.radius + finalBoss.radius;
                if (finalBoss.alive && lengthSquared(projectile.position - finalBoss.position) <= collisionRadius * collisionRadius) {
                    finalBoss.health = std::max(0, finalBoss.health - projectile.damage);
                    finalBoss.alive = finalBoss.health > 0;
                    projectile.alive = false;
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
        Player* target = phase_ == GamePhase::finalBattle
            ? playerById(PlayerId::two)
            : nearestLivingPlayer(enemy.position);
        if (target == nullptr || !target->alive) {
            continue;
        }

        const float collisionRadius = enemy.radius + target->radius;
        if (enemy.alive && enemy.contactCooldownRemaining <= kEpsilon
            && lengthSquared(enemy.position - target->position) <= collisionRadius * collisionRadius) {
            target->health = std::max(0, target->health - enemy.contactDamage);
            target->alive = target->health > 0;
            enemy.contactCooldownRemaining = config_.enemyContactCooldown;
        }
    }

    if (phase_ == GamePhase::finalBattle) {
        Player& finalBoss = players_[playerIndex(PlayerId::one)];
        Player& playerTwo = players_[playerIndex(PlayerId::two)];
        const float collisionRadius = finalBoss.radius + playerTwo.radius;
        if (finalBoss.alive && playerTwo.alive && finalBoss.contactCooldownRemaining <= kEpsilon
            && lengthSquared(finalBoss.position - playerTwo.position) <= collisionRadius * collisionRadius) {
            playerTwo.health = std::max(0, playerTwo.health - finalBoss.contactDamage);
            playerTwo.alive = playerTwo.health > 0;
            finalBoss.contactCooldownRemaining = config_.finalBossContactCooldown;
        }
    }

    auto separateActors = [this](Vec2& firstPosition, float firstRadius, Vec2& secondPosition, float secondRadius) {
        const Vec2 direction = separationDirection(firstPosition, secondPosition);
        const float distance = length(secondPosition - firstPosition);
        const float minimumDistance = firstRadius + secondRadius;
        if (distance + kEpsilon >= minimumDistance) {
            return;
        }

        const float overlap = minimumDistance - distance;
        const Vec2 offset = direction * (overlap * 0.5F + 0.01F);
        firstPosition = clampToArena(firstPosition - offset, firstRadius, config_.arenaWidth, config_.arenaHeight);
        secondPosition = clampToArena(secondPosition + offset, secondRadius, config_.arenaWidth, config_.arenaHeight);
    };

    for (int pass = 0; pass < 2; ++pass) {
        for (std::size_t firstIndex = 0; firstIndex < players_.size(); ++firstIndex) {
            for (std::size_t secondIndex = firstIndex + 1; secondIndex < players_.size(); ++secondIndex) {
                Player& first = players_[firstIndex];
                Player& second = players_[secondIndex];
                if (!first.alive || !second.alive) {
                    continue;
                }

                separateActors(first.position, first.radius, second.position, second.radius);
            }
        }

        for (Player& player : players_) {
            if (!player.alive) {
                continue;
            }

            for (Enemy& enemy : enemies_) {
                if (!enemy.alive) {
                    continue;
                }

                separateActors(player.position, player.radius, enemy.position, enemy.radius);
            }
        }

        for (std::size_t firstIndex = 0; firstIndex < enemies_.size(); ++firstIndex) {
            for (std::size_t secondIndex = firstIndex + 1; secondIndex < enemies_.size(); ++secondIndex) {
                Enemy& first = enemies_[firstIndex];
                Enemy& second = enemies_[secondIndex];
                if (!first.alive || !second.alive) {
                    continue;
                }

                separateActors(first.position, first.radius, second.position, second.radius);
            }
        }

        for (Player& player : players_) {
            if (player.alive) {
                player.position = keepCircleOutsideObstacles(player.position, player.radius);
            }
        }

        for (Enemy& enemy : enemies_) {
            if (enemy.alive) {
                enemy.position = keepCircleOutsideObstacles(enemy.position, enemy.radius);
            }
        }
    }

    enemies_.erase(
        std::remove_if(enemies_.begin(), enemies_.end(), [](const Enemy& enemy) {
            return !enemy.alive;
        }),
        enemies_.end());
    obstacles_.erase(
        std::remove_if(obstacles_.begin(), obstacles_.end(), [](const Obstacle& obstacle) {
            return !obstacle.alive;
        }),
        obstacles_.end());
    collectExperienceOrbs();
    projectiles_.erase(
        std::remove_if(projectiles_.begin(), projectiles_.end(), [](const Projectile& projectile) {
            return !projectile.alive;
        }),
        projectiles_.end());

    if (!players_[playerIndex(PlayerId::two)].alive) {
        phase_ = GamePhase::defeated;
    } else if (cooperativeBossDefeated) {
        beginFinalBattle();
    } else if (phase_ == GamePhase::finalBattle && !players_[playerIndex(PlayerId::one)].alive) {
        phase_ = GamePhase::victory;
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
            .form = player.form,
            .isCharging = player.form == PlayerForm::finalBoss && player.bossDashDurationRemaining > kEpsilon,
            .level = player.level,
            .experience = player.experience,
            .experienceToNextLevel = player.experienceToNextLevel,
            .projectileDamage = player.projectileDamage,
            .fireCooldown = player.fireCooldown,
            .moveSpeed = player.moveSpeed,
            .lastUpgrade = player.lastUpgrade,
            .bossFanCooldownRemaining = player.bossFanCooldownRemaining,
            .bossDashCooldownRemaining = player.bossDashCooldownRemaining,
            .bossSummonCooldownRemaining = player.bossSummonCooldownRemaining,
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

    snapshot_.experienceOrbs.clear();
    snapshot_.experienceOrbs.reserve(experienceOrbs_.size());
    for (const ExperienceOrb& orb : experienceOrbs_) {
        snapshot_.experienceOrbs.push_back(ExperienceOrbSnapshot {
            .id = orb.id,
            .position = orb.position,
            .radius = orb.radius,
            .experience = orb.experience,
        });
    }

    snapshot_.obstacles.clear();
    snapshot_.obstacles.reserve(obstacles_.size());
    for (const Obstacle& obstacle : obstacles_) {
        if (!obstacle.alive) {
            continue;
        }

        snapshot_.obstacles.push_back(ObstacleSnapshot {
            .id = obstacle.id,
            .bounds = obstacle.bounds,
            .health = obstacle.health,
            .maxHealth = obstacle.maxHealth,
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
            .isCharging = enemy.type == EnemyType::boss && enemy.chargeDurationRemaining > kEpsilon,
            .isSummoned = enemy.isSummoned,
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
        .finalDialogueLine = finalDialogueLine_,
        .finalDialogueLineCount = kFinalDialogueLineCount,
    };

    emit stateChanged();
}

}  // namespace shooter
