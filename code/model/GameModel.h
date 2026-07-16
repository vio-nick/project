#pragma once

#include <array>
#include <cstdint>
#include <QObject>
#include <random>
#include <vector>

#include "common/GameSnapshot.h"
#include "model/GameConfig.h"

namespace shooter {

class GameModel : public QObject {
    Q_OBJECT

public:
    explicit GameModel(QObject* parent = nullptr);
    explicit GameModel(GameConfig config, QObject* parent = nullptr);

    void restart();
    void pause();
    void resume();
    void tick(float deltaSeconds);
    void setPlayerInput(PlayerId id, const PlayerInput& input);
    void activateBossAbility(BossAbility ability);
    void continueFinalDialogue();
    void selectStage(GameStage stage);

    const GameConfig& config() const;
    GamePhase phase() const;
    const GameSnapshot& snapshot() const;

    void setPlayerPosition(PlayerId id, Vec2 position);

signals:
    void stateChanged();

private:
    struct Player {
        PlayerId id {PlayerId::two};
        Vec2 position {};
        Vec2 aimDirection {1.0F, 0.0F};
        float radius {0.0F};
        float moveSpeed {0.0F};
        float fireCooldown {0.0F};
        float fireCooldownRemaining {0.0F};
        int projectileDamage {0};
        int health {0};
        int maxHealth {0};
        bool alive {true};
        PlayerForm form {PlayerForm::survivor};
        int contactDamage {0};
        float contactCooldownRemaining {0.0F};
        float bossFanCooldownRemaining {0.0F};
        float bossDashCooldownRemaining {0.0F};
        float bossSummonCooldownRemaining {0.0F};
        float bossDashDurationRemaining {0.0F};
        Vec2 bossDashDirection {};
        int level {1};
        int experience {0};
        int experienceToNextLevel {0};
        UpgradeType lastUpgrade {UpgradeType::none};
    };

    struct Projectile {
        int id {0};
        ProjectileFaction faction {ProjectileFaction::player};
        Vec2 position {};
        Vec2 previousPosition {};
        Vec2 velocity {};
        float radius {0.0F};
        float lifetimeRemaining {0.0F};
        int damage {0};
        PlayerId target {PlayerId::two};
        bool alive {true};
    };

    struct Enemy {
        int id {0};
        EnemyType type {EnemyType::chaser};
        Vec2 position {};
        float radius {0.0F};
        float moveSpeed {0.0F};
        int health {0};
        int maxHealth {0};
        int contactDamage {0};
        int projectileDamage {0};
        float contactCooldownRemaining {0.0F};
        float fireCooldownRemaining {0.0F};
        float burstCooldownRemaining {0.0F};
        float chargeCooldownRemaining {0.0F};
        float chargeDurationRemaining {0.0F};
        Vec2 chargeDirection {};
        bool dropsExperience {true};
        bool isSummoned {false};
        bool alive {true};
    };

    struct ExperienceOrb {
        int id {0};
        Vec2 position {};
        float radius {0.0F};
        int experience {1};
        bool alive {true};
    };

    struct Obstacle {
        int id {0};
        Rect bounds {};
        int health {1};
        int maxHealth {1};
        bool alive {true};
    };

    void updatePlayers(float deltaSeconds);
    void updatePlayerOneAutoFire();
    void updateSpawning(float deltaSeconds);
    void updateBossPhase();
    void updateFinalBoss(Player& boss, const PlayerInput& input, float deltaSeconds);
    void updateEnemies(float deltaSeconds);
    void updateProjectiles(float deltaSeconds);
    void spawnProjectile(Player& player);
    void spawnEnemy();
    void spawnBoss();
    void spawnSummonedMinion(const Vec2& position);
    void spawnEnemyProjectile(const Enemy& enemy, PlayerId targetId, Vec2 direction);
    void spawnBossBurst(const Enemy& boss, PlayerId targetId, const Vec2& direction);
    void spawnHostileProjectile(const Vec2& position, float sourceRadius, int damage, float speed, PlayerId targetId, Vec2 direction);
    void spawnFinalBossFan(Player& boss);
    void beginFinalBattle();
    void startFinalBattle();
    void spawnExperienceOrb(const Vec2& position);
    void collectExperienceOrbs();
    void grantExperience(Player& player, int amount);
    void applyRandomUpgrade(Player& player);
    void initializeObstacles();
    Vec2 moveWithObstacleBlocking(Vec2 startPosition, Vec2 delta, float radius, int* blockedObstacleId = nullptr) const;
    Vec2 keepCircleOutsideObstacles(Vec2 position, float radius) const;
    int obstacleIndexById(int id) const;
    bool segmentHitsObstacle(const Vec2& from, const Vec2& to, float radius, const Obstacle& obstacle) const;
    void damageObstacle(int obstacleId, int damage);
    void resolveCollisions();
    void syncSnapshot();

    Player* playerById(PlayerId id);
    const Player* playerById(PlayerId id) const;
    Player* nearestLivingPlayer(const Vec2& position);
    const Enemy* nearestLivingEnemy(const Vec2& position) const;

    GameConfig config_ {};
    GamePhase phase_ {GamePhase::playing};
    GamePhase phaseBeforePause_ {GamePhase::playing};
    float elapsedSeconds_ {0.0F};
    int nextProjectileId_ {1};
    int nextEnemyId_ {1};
    int nextExperienceOrbId_ {1};
    int spawnSequence_ {0};
    int defeatedEnemyCount_ {0};
    float enemySpawnCooldownRemaining_ {0.0F};
    bool bossSpawned_ {false};
    int finalDialogueLine_ {0};
    std::array<PlayerInput, 2> inputs_ {};
    std::array<Player, 2> players_ {};
    std::vector<Enemy> enemies_ {};
    std::vector<Projectile> projectiles_ {};
    std::vector<ExperienceOrb> experienceOrbs_ {};
    std::vector<Obstacle> obstacles_ {};
    std::uint32_t initialUpgradeRandomSeed_ {0};
    std::mt19937 upgradeRandomEngine_ {};
    std::mt19937 enemySpawnRandomEngine_ {};
    GameSnapshot snapshot_ {};
};

}  // namespace shooter
