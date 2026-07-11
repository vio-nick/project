#pragma once

#include <QObject>
#include <QSizeF>

#include "common/GameSnapshot.h"
#include "common/Types.h"
#include "model/GameModel.h"

namespace shooter {

class GameSessionViewModel : public QObject {
    Q_OBJECT

public:
    GameSessionViewModel(
        GameModel& model,
        QObject* parent = nullptr);

    const GameSnapshot& scene() const;
    const HudSnapshot& hud() const;
    QSizeF arenaSize() const;

signals:
    void sceneChanged();
    void hudChanged();
    void arenaSizeChanged();

public slots:
    void advanceFrame(float deltaSeconds);

public:
    void setMoveIntent(MoveIntent intent, bool pressed);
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
    void refreshState();

    GameModel& model_;
    InputState inputState_ {};
    bool paused_ {false};
    GameSnapshot scene_ {};
    HudSnapshot hud_ {};
    QSizeF arenaSize_ {};
};

}  // namespace shooter
