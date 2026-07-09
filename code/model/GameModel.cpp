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

Vec2 rotateVector(const Vec2& value, float radians)
{
    const float cosValue = std::cos(radians);
    const float sinValue = std::sin(radians);
    return {
        value.x * cosValue - value.y * sinValue,
        value.x * sinValue + value.y * cosValue,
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

void GameModel::restart()
{
    phase_ = GamePhase::playing;
    elapsedSeconds_ = 0.0F;
    spawnTimerSeconds_ = currentSpawnInterval();
    pvpSecondsRemaining_ = 0.0F;
    bossSpawned_ = false;
    nextEnemyId_ = 1;
    nextProjectileId_ = 1;
    nextPickupId_ = 1;
    spawnPatternIndex_ = 0;
    winner_.reset();
    inputs_.fill(PlayerInput {});
    random_.seed(1337U);
    enemies_.clear();
    projectiles_.clear();
    pickups_.clear();
    players_.clear();

    players_.push_back(Player {
        .id = PlayerId::one,
        .position = {config_.arenaWidth * 0.25F, config_.arenaHeight * 0.5F},
        .health = config_.playerMaxHealth,
        .maxHealth = config_.playerMaxHealth,
    });

    if (config_.enableSecondPlayer) {
        players_.push_back(Player {
            .id = PlayerId::two,
            .position = {config_.arenaWidth * 0.75F, config_.arenaHeight * 0.5F},
            .health = config_.playerMaxHealth,
            .maxHealth = config_.playerMaxHealth,
        });
    }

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
    updatePickups();
    removeDeadEntities();

    const bool anyPlayerAlive = std::any_of(players_.begin(), players_.end(), [](const Player& player) { return player.alive; });
    if (!anyPlayerAlive) {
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
        player->position = clampToArena(position, config_.playerRadius, config_.arenaWidth, config_.arenaHeight);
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
    enemy.radius = kind == EnemyKind::boss ? config_.bossRadius : config_.enemyRadius;
    enemy.position = clampToArena(position, enemy.radius, config_.arenaWidth, config_.arenaHeight);
    enemy.maxHealth = kind == EnemyKind::boss ? config_.bossHealth : config_.enemyHealth;
    enemy.health = enemy.maxHealth;
    enemy.contactDamage = kind == EnemyKind::boss ? config_.bossContactDamage : config_.enemyContactDamage;
    enemy.moveSpeed = kind == EnemyKind::boss ? config_.bossMoveSpeed : config_.enemyMoveSpeed;
    enemy.projectileCooldownRemaining = kind == EnemyKind::boss ? config_.bossProjectileCooldown : 0.0F;
    enemy.summonCooldownRemaining = kind == EnemyKind::boss ? config_.bossSummonInterval : 0.0F;
    return enemy;
}

void GameModel::clearEnemies()
{
    enemies_.clear();
    syncSnapshot();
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

std::optional<PlayerId> GameModel::findNearestOpponent(PlayerId id) const
{
    const Player* source = findPlayer(id);
    if (source == nullptr) {
        return std::nullopt;
    }

    float bestDistance = 0.0F;
    std::optional<PlayerId> bestId {};

    for (const Player& player : players_) {
        if (!player.alive || player.id == id) {
            continue;
        }

        const float candidateDistance = distanceSquared(source->position, player.position);
        if (!bestId.has_value() || candidateDistance < bestDistance) {
            bestDistance = candidateDistance;
            bestId = player.id;
        }
    }

    return bestId;
}

const GameModel::Enemy* GameModel::findNearestEnemy(const Vec2& origin) const
{
    const Enemy* bestEnemy = nullptr;
    float bestDistance = 0.0F;

    for (const Enemy& enemy : enemies_) {
        if (!enemy.alive) {
            continue;
        }

        const float candidateDistance = distanceSquared(origin, enemy.position);
        if (bestEnemy == nullptr || candidateDistance < bestDistance) {
            bestEnemy = &enemy;
            bestDistance = candidateDistance;
        }
    }

    return bestEnemy;
}

const GameModel::Player* GameModel::findNearestLivingPlayer(const Vec2& origin) const
{
    const Player* bestPlayer = nullptr;
    float bestDistance = 0.0F;

    for (const Player& player : players_) {
        if (!player.alive) {
            continue;
        }

        const float candidateDistance = distanceSquared(origin, player.position);
        if (bestPlayer == nullptr || candidateDistance < bestDistance) {
            bestPlayer = &player;
            bestDistance = candidateDistance;
        }
    }

    return bestPlayer;
}

void GameModel::spawnPlayerProjectile(Player& player)
{
    Vec2 direction {};

    if (phase_ == GamePhase::pvp) {
        const std::optional<PlayerId> targetId = findNearestOpponent(player.id);
        if (targetId.has_value()) {
            const Player* target = findPlayer(*targetId);
            direction = normalized(target->position - player.position);
        }
    } else if (const Enemy* target = findNearestEnemy(player.position)) {
        direction = normalized(target->position - player.position);
    }

    if (lengthSquared(direction) <= kEpsilon) {
        direction = {1.0F, 0.0F};
    }

    const float cooldownScale = 1.0F + static_cast<float>(player.level - 1) * 0.15F;
    const int damage = config_.projectileDamage + (player.level - 1);

    projectiles_.push_back(Projectile {
        .id = nextProjectileId_++,
        .owner = player.id,
        .hostileToPlayers = false,
        .position = player.position,
        .velocity = direction * config_.projectileSpeed,
        .damage = damage,
        .radius = config_.projectileRadius,
        .lifetimeRemaining = config_.projectileLifetime,
    });

    player.fireCooldownRemaining = config_.playerFireCooldown / cooldownScale;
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
        projectiles_.push_back(Projectile {
            .id = nextProjectileId_++,
            .owner = PlayerId::one,
            .hostileToPlayers = true,
            .position = enemy.position + shotDirection * (enemy.radius + config_.bossProjectileRadius + 2.0F),
            .velocity = shotDirection * config_.bossProjectileSpeed,
            .damage = projectileDamage,
            .radius = config_.bossProjectileRadius,
            .lifetimeRemaining = config_.bossProjectileLifetime,
        });
    }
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
    enemy.position = clampToArena(enemy.position, enemy.radius, config_.arenaWidth, config_.arenaHeight);
}

void GameModel::queueBossSummons(const Enemy& enemy, std::vector<Vec2>& summonPositions)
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
        summonPositions.push_back(clampToArena(enemy.position + offset, config_.enemyRadius, config_.arenaWidth, config_.arenaHeight));
    }
}

void GameModel::separateEnemyFromPlayer(Enemy& enemy, const Player& player)
{
    const float minimumDistance = enemy.radius + config_.playerRadius + 0.01F;
    Vec2 direction = normalized(enemy.position - player.position);
    if (lengthSquared(direction) <= kEpsilon) {
        direction = {1.0F, 0.0F};
    }

    Vec2 candidate = clampToArena(player.position + direction * minimumDistance, enemy.radius, config_.arenaWidth, config_.arenaHeight);
    if (!overlaps(candidate, enemy.radius, player.position, config_.playerRadius)) {
        enemy.position = candidate;
        return;
    }

    candidate = clampToArena(player.position - direction * minimumDistance, enemy.radius, config_.arenaWidth, config_.arenaHeight);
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
        candidate = clampToArena(player.position + fallback * minimumDistance, enemy.radius, config_.arenaWidth, config_.arenaHeight);
        if (!overlaps(candidate, enemy.radius, player.position, config_.playerRadius)) {
            enemy.position = candidate;
            return;
        }
    }
}

void GameModel::updatePlayers(float deltaSeconds)
{
    for (Player& player : players_) {
        if (!player.alive) {
            continue;
        }

        const PlayerInput& input = inputs_[indexForPlayer(player.id)];
        const Vec2 moveDirection = normalized({input.moveX, input.moveY});
        player.position += moveDirection * (config_.playerMoveSpeed * deltaSeconds);
        player.position = clampToArena(player.position, config_.playerRadius, config_.arenaWidth, config_.arenaHeight);

        if (input.firing && player.fireCooldownRemaining <= 0.0F) {
            spawnPlayerProjectile(player);
        }
    }
}

void GameModel::updateEnemies(float deltaSeconds)
{
    if (phase_ == GamePhase::victory || phase_ == GamePhase::defeat) {
        return;
    }

    std::vector<Vec2> summonPositions {};

    for (Enemy& enemy : enemies_) {
        if (!enemy.alive) {
            continue;
        }

        if (enemy.kind == EnemyKind::boss) {
            applyBossEnrage(enemy);
            enemy.projectileCooldownRemaining = std::max(0.0F, enemy.projectileCooldownRemaining - deltaSeconds);
            enemy.summonCooldownRemaining = std::max(0.0F, enemy.summonCooldownRemaining - deltaSeconds);
        }

        const Player* target = findNearestLivingPlayer(enemy.position);
        if (target == nullptr) {
            continue;
        }

        const Vec2 direction = normalized(target->position - enemy.position);
        const float targetDistance = distance(enemy.position, target->position);

        if (enemy.kind == EnemyKind::boss
            && targetDistance > config_.bossRangedAttackDistance
            && enemy.projectileCooldownRemaining <= 0.0F) {
            spawnBossProjectile(enemy, direction);
            enemy.projectileCooldownRemaining += config_.bossProjectileCooldown;
        }

        if (enemy.kind == EnemyKind::boss && enemy.summonCooldownRemaining <= 0.0F) {
            queueBossSummons(enemy, summonPositions);
            enemy.summonCooldownRemaining += config_.bossSummonInterval;
        }

        enemy.position += direction * (enemy.moveSpeed * deltaSeconds);
        enemy.position = clampToArena(enemy.position, enemy.radius, config_.arenaWidth, config_.arenaHeight);
    }

    for (const Vec2& position : summonPositions) {
        enemies_.push_back(buildEnemy(position, EnemyKind::grunt));
    }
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

            if (!overlaps(player.position, config_.playerRadius, pickup.position, pickup.radius)) {
                continue;
            }

            awardExperience(player, pickup.amount);
            pickup.alive = false;
            break;
        }
    }
}

void GameModel::processProjectileHits()
{
    for (Projectile& projectile : projectiles_) {
        if (!projectile.alive) {
            continue;
        }

        bool consumed = false;

        if (phase_ == GamePhase::pvp) {
            for (Player& player : players_) {
                if (!player.alive || player.id == projectile.owner) {
                    continue;
                }

                if (!overlaps(projectile.position, projectile.radius, player.position, config_.playerRadius)) {
                    continue;
                }

                player.health = std::max(0, player.health - projectile.damage);
                player.alive = player.health > 0;
                projectile.alive = false;
                consumed = true;

                if (!player.alive) {
                    winner_ = projectile.owner;
                    phase_ = GamePhase::victory;
                }

                break;
            }
        } else {
            if (projectile.hostileToPlayers) {
                for (Player& player : players_) {
                    if (!player.alive || player.invulnerabilityRemaining > 0.0F) {
                        continue;
                    }

                    if (!overlaps(projectile.position, projectile.radius, player.position, config_.playerRadius)) {
                        continue;
                    }

                    player.health = std::max(0, player.health - projectile.damage);
                    player.alive = player.health > 0;
                    player.invulnerabilityRemaining = config_.playerInvulnerabilitySeconds;
                    projectile.alive = false;
                    consumed = true;
                    break;
                }
            } else {
                for (Enemy& enemy : enemies_) {
                    if (!enemy.alive) {
                        continue;
                    }

                    if (!overlaps(projectile.position, projectile.radius, enemy.position, enemy.radius)) {
                        continue;
                    }

                    enemy.health = std::max(0, enemy.health - projectile.damage);
                    enemy.alive = enemy.health > 0;
                    projectile.alive = false;
                    consumed = true;

                    if (!enemy.alive && enemy.kind == EnemyKind::boss) {
                        handleBossDefeat();
                    } else if (!enemy.alive) {
                        pickups_.push_back(Pickup {
                            .id = nextPickupId_++,
                            .kind = PickupKind::experience,
                            .position = enemy.position,
                            .amount = config_.experiencePickupValue,
                            .radius = config_.pickupRadius,
                        });
                    }

                    break;
                }
            }
        }

        if (consumed && phase_ == GamePhase::victory) {
            break;
        }
    }
}

void GameModel::processEnemyContacts()
{
    if (phase_ == GamePhase::pvp) {
        return;
    }

    for (Enemy& enemy : enemies_) {
        if (!enemy.alive) {
            continue;
        }

        for (Player& player : players_) {
            if (!player.alive) {
                continue;
            }

            if (!overlaps(enemy.position, enemy.radius, player.position, config_.playerRadius)) {
                continue;
            }

            if (player.invulnerabilityRemaining <= 0.0F) {
                player.health = std::max(0, player.health - enemy.contactDamage);
                player.alive = player.health > 0;
                player.invulnerabilityRemaining = config_.playerInvulnerabilitySeconds;
            }

            separateEnemyFromPlayer(enemy, player);
        }
    }
}

void GameModel::removeDeadEntities()
{
    enemies_.erase(
        std::remove_if(enemies_.begin(), enemies_.end(), [](const Enemy& enemy) { return !enemy.alive; }),
        enemies_.end());

    projectiles_.erase(
        std::remove_if(projectiles_.begin(), projectiles_.end(), [](const Projectile& projectile) { return !projectile.alive; }),
        projectiles_.end());

    pickups_.erase(
        std::remove_if(pickups_.begin(), pickups_.end(), [](const Pickup& pickup) { return !pickup.alive; }),
        pickups_.end());
}

void GameModel::trySpawnEnemyWave(float deltaSeconds)
{
    spawnTimerSeconds_ -= deltaSeconds;
    while (spawnTimerSeconds_ <= 0.0F) {
        const int side = spawnPatternIndex_ % 4;
        const float lane = 40.0F + static_cast<float>((spawnPatternIndex_ / 4) % 5) * 50.0F;
        Vec2 spawnPosition {};

        switch (side) {
        case 0:
            spawnPosition = {config_.enemyRadius, std::min(config_.arenaHeight - config_.enemyRadius, lane)};
            break;
        case 1:
            spawnPosition = {config_.arenaWidth - config_.enemyRadius, std::min(config_.arenaHeight - config_.enemyRadius, lane)};
            break;
        case 2:
            spawnPosition = {std::min(config_.arenaWidth - config_.enemyRadius, lane), config_.enemyRadius};
            break;
        default:
            spawnPosition = {std::min(config_.arenaWidth - config_.enemyRadius, lane), config_.arenaHeight - config_.enemyRadius};
            break;
        }

        spawnEnemy(spawnPosition, EnemyKind::grunt);
        ++spawnPatternIndex_;
        spawnTimerSeconds_ += currentSpawnInterval();
    }
}

void GameModel::tryEnterBossPhase()
{
    if (bossSpawned_ || elapsedSeconds_ < config_.survivalDuration) {
        return;
    }

    enemies_.clear();
    projectiles_.clear();
    spawnEnemy({config_.arenaWidth * 0.5F, config_.bossRadius + 16.0F}, EnemyKind::boss);
}

void GameModel::handleBossDefeat()
{
    enemies_.clear();
    projectiles_.clear();
    pickups_.clear();

    if (config_.enableSecondPlayer) {
        const int livingPlayers = static_cast<int>(std::count_if(players_.begin(), players_.end(), [](const Player& player) { return player.alive; }));
        if (livingPlayers >= 2) {
            phase_ = GamePhase::pvp;
            pvpSecondsRemaining_ = config_.pvpDuration;
            winner_.reset();
            return;
        }
    }

    phase_ = GamePhase::victory;
    winner_ = PlayerId::one;
}

void GameModel::updatePvpTimer(float deltaSeconds)
{
    if (phase_ != GamePhase::pvp) {
        return;
    }

    pvpSecondsRemaining_ = std::max(0.0F, pvpSecondsRemaining_ - deltaSeconds);
    if (pvpSecondsRemaining_ > 0.0F) {
        return;
    }

    const Player* bestPlayer = nullptr;
    for (const Player& player : players_) {
        if (!player.alive) {
            continue;
        }

        if (bestPlayer == nullptr || player.health > bestPlayer->health) {
            bestPlayer = &player;
        }
    }

    if (bestPlayer != nullptr) {
        winner_ = bestPlayer->id;
        phase_ = GamePhase::victory;
    } else {
        phase_ = GamePhase::defeat;
        winner_.reset();
    }
}

void GameModel::awardExperience(Player& player, int amount)
{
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
    snapshot_.pickups.clear();

    for (const Player& player : players_) {
        snapshot_.players.push_back(PlayerSnapshot {
            .id = player.id,
            .position = player.position,
            .radius = config_.playerRadius,
            .health = player.health,
            .maxHealth = player.maxHealth,
            .level = player.level,
            .experience = player.experience,
            .experienceToNextLevel = config_.experiencePerLevel * player.level,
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
            .alive = enemy.alive,
        });
    }

    for (const Projectile& projectile : projectiles_) {
        snapshot_.projectiles.push_back(ProjectileSnapshot {
            .id = projectile.id,
            .owner = projectile.owner,
            .hostileToPlayers = projectile.hostileToPlayers,
            .position = projectile.position,
            .velocity = projectile.velocity,
            .radius = projectile.radius,
            .damage = projectile.damage,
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

    const bool bossActive = std::any_of(enemies_.begin(), enemies_.end(), [](const Enemy& enemy) {
        return enemy.alive && enemy.kind == EnemyKind::boss;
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
