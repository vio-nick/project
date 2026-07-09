#pragma once

#include <QObject>

#include "common/GameSnapshot.h"
#include "model/GameModel.h"

namespace shooter {

class GameViewModel : public QObject {
    Q_OBJECT

public:
    explicit GameViewModel(QObject* parent = nullptr);
    explicit GameViewModel(GameConfig config, QObject* parent = nullptr);

    const GameSnapshot& snapshot() const;
    void tick(float deltaSeconds);

    void setMovementPressed(PlayerId id, float x, float y, bool pressed);
    void setFiring(PlayerId id, bool firing);
    void togglePause();
    void restart();

signals:
    void snapshotChanged();

private:
    struct InputState {
        bool moveUp {false};
        bool moveDown {false};
        bool moveLeft {false};
        bool moveRight {false};
        bool firing {false};
    };

    void syncInputState(PlayerId id);
    void pushInput(PlayerId id);
    void syncSnapshot();

    GameModel model_;
    std::array<InputState, 2> inputStates_ {};
    std::array<PlayerInput, 2> inputs_ {};
    GameSnapshot snapshot_ {};
    bool paused_ {false};
};

}  // namespace shooter
