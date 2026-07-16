#include "view/MainWindow.h"

#include <algorithm>

#include <QKeyEvent>
#include <QStatusBar>

#include "view/GameWidget.h"

namespace shooter {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    gameWidget_ = new GameWidget(this);
    setCentralWidget(gameWidget_);
    resize(980, 590);
    statusBar()->hide();

    connect(gameWidget_, &GameWidget::aimTargetChanged, this, [this](const QPointF& worldPosition) {
        updateAimDirectionFromWorldPosition(&worldPosition);
    });
    connect(gameWidget_, &GameWidget::firingChanged, this, [this](bool firing) {
        playerTwoInputState_.firing = firing;
        syncPlayerInput(PlayerId::two);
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

void MainWindow::syncPlayerInput(PlayerId id)
{
    InputState& inputState = id == PlayerId::one ? playerOneInputState_ : playerTwoInputState_;
    PlayerInput input {};
    // 相反方向相减，按下左右或上下两组按键时会自然抵消为 0。
    input.moveX = static_cast<float>(static_cast<int>(inputState.moveRight) - static_cast<int>(inputState.moveLeft));
    input.moveY = static_cast<float>(static_cast<int>(inputState.moveDown) - static_cast<int>(inputState.moveUp));
    input.firing = inputState.firing;
    input.aimDirection = inputState.aimDirectionPtr != nullptr ? *inputState.aimDirectionPtr : Vec2 {1.0F, 0.0F};
    emit playerInputRequested(id, input);
}

void MainWindow::handleMovementKey(int key, bool pressed)
{
    switch (key) {
    case Qt::Key_W:
        playerOneInputState_.moveUp = pressed;
        syncPlayerInput(PlayerId::one);
        break;
    case Qt::Key_S:
        playerOneInputState_.moveDown = pressed;
        syncPlayerInput(PlayerId::one);
        break;
    case Qt::Key_A:
        playerOneInputState_.moveLeft = pressed;
        syncPlayerInput(PlayerId::one);
        break;
    case Qt::Key_D:
        playerOneInputState_.moveRight = pressed;
        syncPlayerInput(PlayerId::one);
        break;
    case Qt::Key_Up:
        playerTwoInputState_.moveUp = pressed;
        syncPlayerInput(PlayerId::two);
        break;
    case Qt::Key_Down:
        playerTwoInputState_.moveDown = pressed;
        syncPlayerInput(PlayerId::two);
        break;
    case Qt::Key_Left:
        playerTwoInputState_.moveLeft = pressed;
        syncPlayerInput(PlayerId::two);
        break;
    case Qt::Key_Right:
        playerTwoInputState_.moveRight = pressed;
        syncPlayerInput(PlayerId::two);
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
    case Qt::Key_Space:
    case Qt::Key_Return:
    case Qt::Key_Enter:
        emit finalDialogueContinueRequested();
        break;
    case Qt::Key_1:
        emit stageSelectionRequested(GameStage::survival);
        break;
    case Qt::Key_2:
        emit stageSelectionRequested(GameStage::boss);
        break;
    case Qt::Key_3:
        emit stageSelectionRequested(GameStage::pvp);
        break;
    case Qt::Key_P:
        emit pauseRequested();
        break;
    case Qt::Key_R:
        emit restartRequested();
        syncPlayerInput(PlayerId::one);
        syncPlayerInput(PlayerId::two);
        break;
    case Qt::Key_F:
        emit bossAbilityRequested(BossAbility::fanBurst);
        break;
    case Qt::Key_G:
        emit bossAbilityRequested(BossAbility::dash);
        break;
    case Qt::Key_H:
        emit bossAbilityRequested(BossAbility::summon);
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

    const auto playerTwo = std::find_if(scene_->players.cbegin(), scene_->players.cend(), [](const PlayerSnapshot& player) {
        return player.id == PlayerId::two;
    });
    if (playerTwo == scene_->players.cend()) {
        return;
    }

    const Vec2 playerPosition = playerTwo->position;
    const Vec2 worldTarget {
        static_cast<float>(worldPosition->x()),
        static_cast<float>(worldPosition->y()),
    };
    // 鼠标位置先映射到场地坐标，再换算成从玩家指向目标的单位方向。
    const Vec2 aimDirection = normalized(worldTarget - playerPosition);
    if (lengthSquared(aimDirection) <= 0.0001F) {
        return;
    }

    playerTwoAimDirection_ = aimDirection;
    syncPlayerInput(PlayerId::two);
}

}  // namespace shooter
