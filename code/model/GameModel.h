#pragma once

#include <QObject>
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
        float fireCooldownRemaining {0.0F};
        bool alive {true};
    };

    struct Projectile {
        int id {0};
        PlayerId owner {PlayerId::two};
        Vec2 position {};
        Vec2 velocity {};
        float radius {0.0F};
        float lifetimeRemaining {0.0F};
        int damage {0};
        bool alive {true};
    };

    void updatePlayer(float deltaSeconds);
    void updateProjectiles(float deltaSeconds);
    void spawnProjectile();
    void syncSnapshot();

    GameConfig config_ {};
    GamePhase phase_ {GamePhase::playing};
    float elapsedSeconds_ {0.0F};
    int nextProjectileId_ {1};
    PlayerInput input_ {};
    Player player_ {};
    std::vector<Projectile> projectiles_ {};
    GameSnapshot snapshot_ {};
};

}  // namespace shooter
