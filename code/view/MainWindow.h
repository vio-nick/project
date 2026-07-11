#pragma once

#include <QMainWindow>
#include <QPointF>

#include "common/Types.h"
#include "view/ViewBindings.h"

namespace shooter {

class GameWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    void setSceneAccessor(SceneAccessor accessor);
    void setArenaSizeAccessor(ArenaSizeAccessor accessor);
    void setWindowTitleAccessor(TextAccessor accessor);
    void setStatusMessageAccessor(TextAccessor accessor);
    void setPlayerInputCommand(PlayerInputCommand command);
    void setPauseCommand(ActionCommand command);
    void setRestartCommand(ActionCommand command);

    void refreshScene();
    void refreshArenaSize();
    void refreshHud();

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private:
    struct InputState {
        bool moveUp {false};
        bool moveDown {false};
        bool moveLeft {false};
        bool moveRight {false};
        bool firing {false};
        Vec2* aimDirectionPtr {nullptr};
    };

    void syncPlayerInput();
    void handleMovementKey(int key, bool pressed);
    void handleActionKey(int key, bool pressed);
    void updateAimDirectionFromWorldPosition(const QPointF* worldPosition);

    GameWidget* gameWidget_ {nullptr};
    SceneAccessor sceneAccessor_ {};
    TextAccessor windowTitleAccessor_ {};
    TextAccessor statusMessageAccessor_ {};
    PlayerInputCommand playerInputCommand_ {};
    ActionCommand pauseCommand_ {};
    ActionCommand restartCommand_ {};
    Vec2 aimDirection_ {1.0F, 0.0F};
    InputState inputState_ {.aimDirectionPtr = &aimDirection_};
};

}  // namespace shooter
