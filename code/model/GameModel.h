#pragma once

#include <vector>

#include "common/GameSnapshot.h"
#include "model/GameConfig.h"

namespace shooter {

class GameModelObserver {
public:
    virtual ~GameModelObserver() = default;

    virtual void onModelChanged() = 0;
};

class GameModel {
public:
    GameModel();
    explicit GameModel(GameConfig config);

    void addObserver(GameModelObserver* observer);
    void removeObserver(GameModelObserver* observer);

    void restart();
    void pause();
    void resume();
    void tick(float deltaSeconds);
    void setPlayerInput(PlayerId id, const PlayerInput& input);

    const GameConfig& config() const;
    GamePhase phase() const;
    const GameSnapshot& snapshot() const;

    void setPlayerPosition(PlayerId id, Vec2 position);

private:
    struct Player {
        PlayerId id {PlayerId::two};
        Vec2 position {};
        Vec2 aimDirection {1.0F, 0.0F};
        float radius {0.0F};
        float moveSpeed {0.0F};
        float fireCooldownRemaining {0.0F};
        int health {0};
        int maxHealth {0};
        bool alive {true};
    };

    struct Projectile {
        int id {0};
        ProjectileFaction faction {ProjectileFaction::player};
        Vec2 position {};
        Vec2 velocity {};
        float radius {0.0F};
        float lifetimeRemaining {0.0F};
        int damage {0};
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
        float contactCooldownRemaining {0.0F};
        float fireCooldownRemaining {0.0F};
        bool alive {true};
    };

    void updatePlayer(float deltaSeconds);
    void updateSpawning(float deltaSeconds);
    void updateEnemies(float deltaSeconds);
    void updateProjectiles(float deltaSeconds);
    void spawnProjectile();
    void spawnEnemy();
    void spawnEnemyProjectile(const Enemy& enemy);
    void resolveCollisions();
    void syncSnapshot();
    void notifyObservers();

    GameConfig config_ {};
    GamePhase phase_ {GamePhase::playing};
    float elapsedSeconds_ {0.0F};
    int nextProjectileId_ {1};
    int nextEnemyId_ {1};
    int spawnSequence_ {0};
    int defeatedEnemyCount_ {0};
    float enemySpawnCooldownRemaining_ {0.0F};
    PlayerInput input_ {};
    Player player_ {};
    std::vector<Enemy> enemies_ {};
    std::vector<Projectile> projectiles_ {};
    std::vector<GameModelObserver*> observers_ {};
    GameSnapshot snapshot_ {};
};

}  // namespace shooter
