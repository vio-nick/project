#pragma once

#include <array>

#include <QObject>

#include "common/GameSnapshot.h"

namespace shooter {

class GameViewModel : public QObject {
    Q_OBJECT

public:
    explicit GameViewModel(QObject* parent = nullptr);

    const GameSnapshot& snapshot() const;
    void tick(float deltaSeconds);

    void setMovementPressed(PlayerId id, float x, float y, bool pressed);
    void setFiring(PlayerId id, bool firing);
    void togglePause();
    void restart();

signals:
    void snapshotChanged();

private:
    struct RuntimePlayer {
        PlayerSnapshot snapshot {};
        PlayerInput input {};
        float fireCooldownRemaining {0.0F};
    };

    void initializeMockState();
    RuntimePlayer* runtimePlayer(PlayerId id);
    const RuntimePlayer* runtimePlayer(PlayerId id) const;
    void updatePlayers(float deltaSeconds);
    void updateProjectiles(float deltaSeconds);
    void updateEnemies(float deltaSeconds);
    void syncSnapshot();

    std::array<RuntimePlayer, 2> runtimePlayers_ {};
    int activePlayerCount_ {2};
    GameSnapshot snapshot_ {};
    float arenaWidth_ {960.0F};
    float arenaHeight_ {540.0F};
    float elapsedSeconds_ {0.0F};
    int nextProjectileId_ {1};
    bool paused_ {false};
};

}  // namespace shooter
