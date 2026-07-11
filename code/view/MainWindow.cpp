#include "view/MainWindow.h"

#include <utility>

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

    connect(gameWidget_, &GameWidget::aimTargetChanged, this, [this](const QPointF& worldPosition) {
        updateAimDirectionFromWorldPosition(&worldPosition);
    });
    connect(gameWidget_, &GameWidget::firingChanged, this, [this](bool firing) {
        inputState_.firing = firing;
        syncPlayerInput();
    });
}

void MainWindow::setSceneAccessor(SceneAccessor accessor)
{
    sceneAccessor_ = accessor;
    gameWidget_->setSceneAccessor(std::move(accessor));
}

void MainWindow::setArenaSizeAccessor(ArenaSizeAccessor accessor)
{
    gameWidget_->setArenaSizeAccessor(std::move(accessor));
}

void MainWindow::setWindowTitleAccessor(TextAccessor accessor)
{
    windowTitleAccessor_ = std::move(accessor);
}

void MainWindow::setStatusMessageAccessor(TextAccessor accessor)
{
    statusMessageAccessor_ = std::move(accessor);
}

void MainWindow::setPlayerInputCommand(PlayerInputCommand command)
{
    playerInputCommand_ = std::move(command);
}

void MainWindow::setPauseCommand(ActionCommand command)
{
    pauseCommand_ = std::move(command);
}

void MainWindow::setRestartCommand(ActionCommand command)
{
    restartCommand_ = std::move(command);
}

void MainWindow::refreshScene()
{
    gameWidget_->refreshScene();
}

void MainWindow::refreshArenaSize()
{
    gameWidget_->refreshArenaSize();
}

void MainWindow::refreshHud()
{
    if (windowTitleAccessor_) {
        const QString* windowTitle = windowTitleAccessor_();
        if (windowTitle != nullptr) {
            setWindowTitle(*windowTitle);
        }
    }

    if (statusMessageAccessor_) {
        const QString* statusMessage = statusMessageAccessor_();
        if (statusMessage != nullptr) {
            statusBar()->showMessage(*statusMessage);
            return;
        }
    }

    statusBar()->clearMessage();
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

void MainWindow::syncPlayerInput()
{
    if (!playerInputCommand_) {
        return;
    }

    PlayerInput input {};
    input.moveX = static_cast<float>(static_cast<int>(inputState_.moveRight) - static_cast<int>(inputState_.moveLeft));
    input.moveY = static_cast<float>(static_cast<int>(inputState_.moveDown) - static_cast<int>(inputState_.moveUp));
    input.firing = inputState_.firing;
    input.aimDirection = inputState_.aimDirectionPtr != nullptr ? *inputState_.aimDirectionPtr : Vec2 {1.0F, 0.0F};
    playerInputCommand_(&input);
}

void MainWindow::handleMovementKey(int key, bool pressed)
{
    switch (key) {
    case Qt::Key_Up:
        inputState_.moveUp = pressed;
        syncPlayerInput();
        break;
    case Qt::Key_Down:
        inputState_.moveDown = pressed;
        syncPlayerInput();
        break;
    case Qt::Key_Left:
        inputState_.moveLeft = pressed;
        syncPlayerInput();
        break;
    case Qt::Key_Right:
        inputState_.moveRight = pressed;
        syncPlayerInput();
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
            syncPlayerInput();
        }
        break;
    default:
        break;
    }
}

void MainWindow::updateAimDirectionFromWorldPosition(const QPointF* worldPosition)
{
    if (worldPosition == nullptr || !sceneAccessor_) {
        return;
    }

    const GameSnapshot* scene = sceneAccessor_();
    if (scene == nullptr || scene->players.empty()) {
        return;
    }

    const Vec2 playerPosition = scene->players.front().position;
    const Vec2 worldTarget {
        static_cast<float>(worldPosition->x()),
        static_cast<float>(worldPosition->y()),
    };
    const Vec2 aimDirection = normalized(worldTarget - playerPosition);
    if (lengthSquared(aimDirection) <= 0.0001F) {
        return;
    }

    aimDirection_ = aimDirection;
    syncPlayerInput();
}

}  // namespace shooter
