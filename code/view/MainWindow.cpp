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

    connect(gameWidget_, &GameWidget::aimTargetChanged, this, [this](const QPointF& worldPosition) {
        updateAimDirectionFromWorldPosition(&worldPosition);
    });
    connect(gameWidget_, &GameWidget::firingChanged, this, [this](bool firing) {
        inputState_.firing = firing;
        syncPlayerInput();
    });
}

void MainWindow::setScene(SceneProperty scene)
{
    scene_ = scene;
    gameWidget_->setScene(scene_);
}

void MainWindow::setArenaSize(ArenaSizeProperty arenaSize)
{
    gameWidget_->setArenaSize(arenaSize);
}

void MainWindow::setWindowTitleProperty(TextProperty windowTitle)
{
    windowTitle_ = windowTitle;
}

void MainWindow::setStatusMessage(TextProperty statusMessage)
{
    statusMessage_ = statusMessage;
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
    if (windowTitle_ != nullptr) {
        setWindowTitle(*windowTitle_);
    }

    if (statusMessage_ != nullptr) {
        statusBar()->showMessage(*statusMessage_);
        return;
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
    PlayerInput input {};
    // 相反方向相减，按下左右或上下两组按键时会自然抵消为 0。
    input.moveX = static_cast<float>(static_cast<int>(inputState_.moveRight) - static_cast<int>(inputState_.moveLeft));
    input.moveY = static_cast<float>(static_cast<int>(inputState_.moveDown) - static_cast<int>(inputState_.moveUp));
    input.firing = inputState_.firing;
    input.aimDirection = inputState_.aimDirectionPtr != nullptr ? *inputState_.aimDirectionPtr : Vec2 {1.0F, 0.0F};
    emit playerInputRequested(input);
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
        emit pauseRequested();
        break;
    case Qt::Key_R:
        emit restartRequested();
        syncPlayerInput();
        break;
    default:
        break;
    }
}

void MainWindow::updateAimDirectionFromWorldPosition(const QPointF* worldPosition)
{
    if (worldPosition == nullptr || scene_ == nullptr) {
        return;
    }

    if (scene_->players.empty()) {
        return;
    }

    const Vec2 playerPosition = scene_->players.front().position;
    const Vec2 worldTarget {
        static_cast<float>(worldPosition->x()),
        static_cast<float>(worldPosition->y()),
    };
    // 鼠标位置先映射到场地坐标，再换算成从玩家指向目标的单位方向。
    const Vec2 aimDirection = normalized(worldTarget - playerPosition);
    if (lengthSquared(aimDirection) <= 0.0001F) {
        return;
    }

    aimDirection_ = aimDirection;
    syncPlayerInput();
}

}  // namespace shooter
