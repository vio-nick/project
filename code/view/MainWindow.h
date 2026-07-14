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

    void setScene(SceneProperty scene);
    void setArenaSize(ArenaSizeProperty arenaSize);
    void setWindowTitleProperty(TextProperty windowTitle);
    void setStatusMessage(TextProperty statusMessage);
public slots:
    void refreshScene();
    void refreshArenaSize();
    void refreshHud();

signals:
    void playerInputRequested(const PlayerInput& input);
    void pauseRequested();
    void restartRequested();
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
    SceneProperty scene_ {nullptr};
    TextProperty windowTitle_ {nullptr};
    TextProperty statusMessage_ {nullptr};
    Vec2 aimDirection_ {1.0F, 0.0F};
    InputState inputState_ {.aimDirectionPtr = &aimDirection_};
};

}  // namespace shooter
