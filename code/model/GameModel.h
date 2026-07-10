#pragma once

#include <array>
#include <optional>
#include <random>
#include <vector>

#include "common/GameSnapshot.h"
#include "model/GameConfig.h"

namespace shooter {

class GameModel {
public:
    GameModel();
    explicit GameModel(GameConfig config);

    void restart();
    void tick(float deltaSeconds);
    void setPlayerInput(PlayerId id, const PlayerInput& input);

    const GameConfig& config() const;
    GamePhase phase() const;
    const GameSnapshot& snapshot() const;

    void setPlayerPosition(PlayerId id, Vec2 position);
    void setPlayerHealth(PlayerId id, int health);
    void spawnEnemy(Vec2 position, EnemyKind kind = EnemyKind::warrior);
    void clearEnemies();

private:
    struct Player {
        PlayerId id {PlayerId::one};
        PlayerRole role {PlayerRole::support};
        Vec2 position {};
        Vec2 aimDirection {1.0F, 0.0F};
        int health {0};
        int maxHealth {0};
        int level {1};
        int experience {0};
        float radius {0.0F};
        float moveSpeed {0.0F};
        int contactDamage {0};
        float fireCooldownRemaining {0.0F};
        float invulnerabilityRemaining {0.0F};
        float slowRemaining {0.0F};
        float weakenRemaining {0.0F};
        float silenceRemaining {0.0F};
        float primarySkillCooldownRemaining {0.0F};
        float secondarySkillCooldownRemaining {0.0F};
        float tertiarySkillCooldownRemaining {0.0F};
        bool autoAim {false};
        bool canLevel {true};
        bool alive {true};
    };

    struct Enemy {
        int id {0};
        EnemyKind kind {EnemyKind::warrior};
        Vec2 position {};
        int health {0};
        int maxHealth {0};
        int contactDamage {0};
        float radius {0.0F};
        float moveSpeed {0.0F};
        float attackRange {0.0F};
        float invulnerabilityRemaining {0.0F};
        float projectileCooldownRemaining {0.0F};
        float summonCooldownRemaining {0.0F};
        float chargeCooldownRemaining {0.0F};
        float stompCooldownRemaining {0.0F};
        float chargeRemaining {0.0F};
        Vec2 chargeDirection {};
        Vec2 trackedTargetPosition {};
        float targetMemoryRemaining {0.0F};
        float navigationBias {1.0F};
        float stuckSeconds {0.0F};
        float hiddenSightLossSeconds {0.0F};
        int bossThresholdsTriggered {0};
        bool entranceBurstPending {false};
        bool summonShieldActive {false};
        bool enraged {false};
        bool alive {true};
    };

    struct Projectile {
        int id {0};
        PlayerId owner {PlayerId::one};
        bool hostileToPlayers {false};
        EnemyKind sourceKind {EnemyKind::warrior};
        ProjectileEffectKind effectKind {ProjectileEffectKind::none};
        Vec2 position {};
        Vec2 velocity {};
        int damage {0};
        float radius {0.0F};
        float lifetimeRemaining {0.0F};
        bool alive {true};
    };

    struct Obstacle {
        int id {0};
        ObstacleRect bounds {};
        int health {0};
        int maxHealth {0};
        bool alive {true};
    };

    struct Pickup {
        int id {0};
        PickupKind kind {PickupKind::experience};
        Vec2 position {};
        int amount {0};
        float radius {0.0F};
        bool alive {true};
    };

    struct ImpactEffect {
        ImpactEffectKind kind {ImpactEffectKind::warriorMelee};
        Vec2 position {};
        float radius {0.0F};
        float remainingSeconds {0.0F};
    };

    Player* findPlayer(PlayerId id);
    const Player* findPlayer(PlayerId id) const;
    const Enemy* findNearestEnemy(const Vec2& origin) const;
    const Player* findNearestLivingPlayer(const Vec2& origin, bool preferNonBossTargets = false) const;
    Player* findFinalBossPlayer();
    const Player* findFinalBossPlayer() const;
    Player* findSurvivorPlayer();
    const Player* findSurvivorPlayer() const;
    void initializeDefaultObstacles();
    Enemy buildEnemy(Vec2 position, EnemyKind kind);
    EnemyKind randomSpecialEnemyKind();
    int averagePlayerLevel() const;
    void spawnPlayerProjectile(Player& player);
    void spawnEnemyProjectile(const Enemy& enemy, const Vec2& direction, float speed, float radius, float lifetime, int damage, ProjectileEffectKind effectKind);
    void spawnPlayerBossProjectile(const Player& player, const Vec2& direction, int damage);
    void spawnBossProjectile(const Enemy& enemy, const Vec2& direction);
    void spawnBossRingBurst(const Enemy& enemy);
    void triggerPlayerBossBarrage(Player& player);
    void triggerPlayerBossMeteor(Player& player);
    void triggerPlayerBossSummon(Player& player);
    void enterFinalePhase();
    void applyBossEnrage(Enemy& enemy);
    void triggerBossShieldPhase(Enemy& enemy);
    void queueBossSummons(const Enemy& enemy, std::vector<Enemy>& summons);
    void separateEnemyFromPlayer(Enemy& enemy, const Player& player);
    void addImpactEffect(ImpactEffectKind kind, Vec2 position, float radius, float duration);
    void applyHostileProjectileToPlayer(Player& player, const Projectile& projectile);
    void executeBossStomp(Enemy& enemy);
    void startBossCharge(Enemy& enemy, const Vec2& direction);
    void updateBossShieldState();
    bool hasObstacleLineOfSight(Vec2 from, Vec2 to, float padding = 0.0F) const;
    const Obstacle* findPrimaryBlockingObstacle(Vec2 from, Vec2 to, float padding = 0.0F) const;
    Obstacle* findPrimaryBlockingObstacleMutable(Vec2 from, Vec2 to, float padding = 0.0F);
    Vec2 chooseBossSearchTarget(const Enemy& enemy, Vec2 targetPosition) const;
    Vec2 chooseEnemyMovementDirection(const Enemy& enemy, Vec2 desiredDirection, Vec2 targetPosition, float moveDistance) const;
    void applyEnemyMovement(Enemy& enemy, Vec2 desiredDirection, Vec2 targetPosition, float moveDistance, float deltaSeconds);
    void damageObstacle(Obstacle& obstacle, int damage, Vec2 impactPosition, float effectRadius, ImpactEffectKind effectKind);
    void updatePlayers(float deltaSeconds);
    void updateEnemies(float deltaSeconds);
    void updateProjectiles(float deltaSeconds);
    void updatePickups();
    void updateEffects(float deltaSeconds);
    void processProjectileHits();
    void processEnemyContacts();
    void processFinaleContacts();
    void removeDeadEntities();
    void trySpawnEnemyWave(float deltaSeconds);
    void tryEnterBossPhase();
    void handleBossDefeat();
    void awardExperience(Player& player, int amount);
    void syncSnapshot();
    Vec2 resolveObstacleCollisions(Vec2 position, float radius) const;
    Vec2 moveWithObstacleCollisions(Vec2 position, Vec2 delta, float radius) const;
    bool overlapsAnyObstacle(const Vec2& position, float radius) const;
    float currentSpawnInterval() const;
    float nextSpawnInterval();
    float nextBossSpawnTriggerTime();
    Vec2 randomArenaEdgePosition(float radius);
    int randomInt(int minValue, int maxValue);
    float randomFloat(float minValue, float maxValue);

    GameConfig config_ {};
    GamePhase phase_ {GamePhase::playing};
    float elapsedSeconds_ {0.0F};
    float spawnTimerSeconds_ {0.0F};
    float bossSpawnTriggerSeconds_ {0.0F};
    bool bossSpawned_ {false};
    int nextEnemyId_ {1};
    int nextProjectileId_ {1};
    int nextPickupId_ {1};
    int nextObstacleId_ {1};
    std::optional<PlayerId> winner_ {};
    std::array<PlayerInput, 2> inputs_ {};
    std::vector<Player> players_ {};
    std::vector<Enemy> enemies_ {};
    std::vector<Projectile> projectiles_ {};
    std::vector<Obstacle> obstacles_ {};
    std::vector<Pickup> pickups_ {};
    std::vector<ImpactEffect> effects_ {};
    GameSnapshot snapshot_ {};
    std::mt19937 random_ {1337U};
};

}  // namespace shooter
