#include "view/MainWindow.h"

#include <QKeyEvent>
#include <QStatusBar>

#include "view/GameWidget.h"

namespace shooter {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    gameWidget_ = new GameWidget(this);
    setCentralWidget(gameWidget_);
    resize(980, 620);
}

void MainWindow::setScene(const GameSnapshot& scene)
{
    gameWidget_->setScene(scene);
}

void MainWindow::setArenaSize(const QSizeF& arenaSize)
{
    gameWidget_->setArenaSize(arenaSize);
}

void MainWindow::setWindowTitleText(const QString& windowTitle)
{
    setWindowTitle(windowTitle);
}

void MainWindow::setStatusMessageText(const QString& statusMessage)
{
    statusBar()->showMessage(statusMessage);
}

void MainWindow::setMoveCommand(MoveCommand command)
{
    moveCommand_ = std::move(command);
}

void MainWindow::setAimCommand(AimCommand command)
{
    gameWidget_->setAimCommand(std::move(command));
}

void MainWindow::setFiringCommand(FiringCommand command)
{
    gameWidget_->setFiringCommand(std::move(command));
}

void MainWindow::setPauseCommand(ActionCommand command)
{
    pauseCommand_ = std::move(command);
}

void MainWindow::setRestartCommand(ActionCommand command)
{
    restartCommand_ = std::move(command);
}

void MainWindow::keyPressEvent(QKeyEvent* event)
{
    if (event->isAutoRepeat()) {
        return;
    }

    handleMovementKey(event->key(), true);
    handleActionKey(event->key(), true);
}

void MainWindow::keyReleaseEvent(QKeyEvent* event)
{
    if (event->isAutoRepeat()) {
        return;
    }

    handleMovementKey(event->key(), false);
    handleActionKey(event->key(), false);
}

void MainWindow::handleMovementKey(int key, bool pressed)
{
    if (!moveCommand_) {
        return;
    }

    switch (key) {
    case Qt::Key_Up:
        moveCommand_(MoveIntent::up, pressed);
        break;
    case Qt::Key_Down:
        moveCommand_(MoveIntent::down, pressed);
        break;
    case Qt::Key_Left:
        moveCommand_(MoveIntent::left, pressed);
        break;
    case Qt::Key_Right:
        moveCommand_(MoveIntent::right, pressed);
        break;
    default:
        break;
    }
}

void MainWindow::handleActionKey(int key, bool pressed)
{
    if (!pressed) {
        return;
    }

    switch (key) {
    case Qt::Key_P:
        if (pauseCommand_) {
            pauseCommand_();
        }
        break;
    case Qt::Key_R:
        if (restartCommand_) {
            restartCommand_();
        }
        break;
    default:
        break;
    }
}

}  // namespace shooter
