#include "view/MainWindow.h"

#include <QKeyEvent>
#include <QStatusBar>

#include "view/GameWidget.h"
#include "viewmodel/GameHudViewModel.h"
#include "viewmodel/GameSceneViewModel.h"
#include "viewmodel/GameSessionViewModel.h"

namespace shooter {

MainWindow::MainWindow(
    GameSceneViewModel* sceneViewModel,
    GameHudViewModel* hudViewModel,
    GameSessionViewModel* sessionViewModel,
    QWidget* parent)
    : QMainWindow(parent)
    , sceneViewModel_(sceneViewModel)
    , hudViewModel_(hudViewModel)
    , sessionViewModel_(sessionViewModel)
{
    gameWidget_ = new GameWidget(sceneViewModel_, this);
    setCentralWidget(gameWidget_);
    resize(980, 620);
    bindViewModels();

    connect(gameWidget_, &GameWidget::aimTargetChanged, this, [this](const QPointF& worldPosition) {
        if (sessionViewModel_ != nullptr) {
            sessionViewModel_->setAimTarget({static_cast<float>(worldPosition.x()), static_cast<float>(worldPosition.y())});
        }
    });
    connect(gameWidget_, &GameWidget::firingChanged, this, [this](bool firing) {
        if (sessionViewModel_ != nullptr) {
            sessionViewModel_->setFiring(firing);
        }
    });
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

void MainWindow::bindViewModels()
{
    if (hudViewModel_ == nullptr) {
        return;
    }

    connect(hudViewModel_, &GameHudViewModel::windowTitleChanged, this, [this]() {
        setWindowTitle(hudViewModel_->windowTitle());
    });
    connect(hudViewModel_, &GameHudViewModel::statusMessageChanged, this, [this]() {
        statusBar()->showMessage(hudViewModel_->statusMessage());
    });

    setWindowTitle(hudViewModel_->windowTitle());
    statusBar()->showMessage(hudViewModel_->statusMessage());
}

void MainWindow::handleMovementKey(int key, bool pressed)
{
    if (sessionViewModel_ == nullptr) {
        return;
    }

    switch (key) {
    case Qt::Key_Up:
        sessionViewModel_->setMoveUpPressed(pressed);
        break;
    case Qt::Key_Down:
        sessionViewModel_->setMoveDownPressed(pressed);
        break;
    case Qt::Key_Left:
        sessionViewModel_->setMoveLeftPressed(pressed);
        break;
    case Qt::Key_Right:
        sessionViewModel_->setMoveRightPressed(pressed);
        break;
    default:
        break;
    }
}

void MainWindow::handleActionKey(int key, bool pressed)
{
    if (sessionViewModel_ == nullptr || !pressed) {
        return;
    }

    switch (key) {
    case Qt::Key_P:
        sessionViewModel_->togglePause();
        break;
    case Qt::Key_R:
        sessionViewModel_->restart();
        break;
    default:
        break;
    }
}

}  // namespace shooter
