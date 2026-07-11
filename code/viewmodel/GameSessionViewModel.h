#pragma once

#include <QObject>

#include "common/Types.h"
#include "model/GameModel.h"

namespace shooter {

class GameHudViewModel;
class GameSceneViewModel;

class GameSessionViewModel : public QObject {
    Q_OBJECT

public:
    GameSessionViewModel(
        GameModel& model,
        GameSceneViewModel& sceneViewModel,
        GameHudViewModel& hudViewModel,
        QObject* parent = nullptr);

public slots:
    void advanceFrame(float deltaSeconds);

public:
    void setMoveUpPressed(bool pressed);
    void setMoveDownPressed(bool pressed);
    void setMoveLeftPressed(bool pressed);
    void setMoveRightPressed(bool pressed);
    void setAimTarget(Vec2 worldPosition);
    void setFiring(bool firing);
    void togglePause();
    void restart();

private:
    struct InputState {
        bool moveUp {false};
        bool moveDown {false};
        bool moveLeft {false};
        bool moveRight {false};
        bool firing {false};
        Vec2 aimDirection {1.0F, 0.0F};
    };

    void syncModelInput();
    void refreshViewModels();

    GameModel& model_;
    GameSceneViewModel& sceneViewModel_;
    GameHudViewModel& hudViewModel_;
    InputState inputState_ {};
    bool paused_ {false};
};

}  // namespace shooter
