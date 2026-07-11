#pragma once

#include <QObject>
#include <QSizeF>

#include "common/GameSnapshot.h"
#include "model/GameModel.h"

namespace shooter {

class GameViewModel : public QObject {
    Q_OBJECT

public:
    explicit GameViewModel(QObject* parent = nullptr);
    explicit GameViewModel(GameConfig config, QObject* parent = nullptr);

    const GameSnapshot& snapshot() const;
    QSizeF logicalArenaSize() const;
    void tick(float deltaSeconds);

    void setMovementPressed(PlayerId id, float x, float y, bool pressed);
    void setFiring(PlayerId id, bool firing);
    void setAimTarget(PlayerId id, Vec2 worldPosition);
    void setBossSkillPressed(PlayerId id, int skillIndex, bool pressed);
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
        bool primarySkill {false};
        bool secondarySkill {false};
        bool tertiarySkill {false};
        Vec2 aimDirection {1.0F, 0.0F};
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
