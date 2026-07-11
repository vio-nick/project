#pragma once

#include <QMainWindow>
#include <QSizeF>

#include "common/Commands.h"
#include "common/GameSnapshot.h"

namespace shooter {

class GameWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    void setScene(const GameSnapshot& scene);
    void setArenaSize(const QSizeF& arenaSize);
    void setWindowTitleText(const QString& windowTitle);
    void setStatusMessageText(const QString& statusMessage);
    void setMoveCommand(MoveCommand command);
    void setAimCommand(AimCommand command);
    void setFiringCommand(FiringCommand command);
    void setPauseCommand(ActionCommand command);
    void setRestartCommand(ActionCommand command);

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private:
    void handleMovementKey(int key, bool pressed);
    void handleActionKey(int key, bool pressed);

    MoveCommand moveCommand_ {};
    ActionCommand pauseCommand_ {};
    ActionCommand restartCommand_ {};
    GameWidget* gameWidget_ {nullptr};
};

}  // namespace shooter
