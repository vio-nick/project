#include "view/MainWindow.h"

#include <QKeyEvent>
#include <QStatusBar>

namespace shooter {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    gameWidget_ = new GameWidget(&viewModel_, this);
    setCentralWidget(gameWidget_);
    resize(980, 620);
    setWindowTitle("Survival Shooter Demo");
    statusBar()->showMessage("P1: WASD, auto-fire, Q/E/F in finale | P2: Arrows + Mouse | P: Pause | R: Restart");

    timer_.setInterval(16);
    connect(&timer_, &QTimer::timeout, this, [this]() {
        viewModel_.tick(0.016F);
    });
    timer_.start();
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
    switch (key) {
    case Qt::Key_W:
        viewModel_.setMovementPressed(PlayerId::one, 0.0F, -1.0F, pressed);
        break;
    case Qt::Key_S:
        viewModel_.setMovementPressed(PlayerId::one, 0.0F, 1.0F, pressed);
        break;
    case Qt::Key_A:
        viewModel_.setMovementPressed(PlayerId::one, -1.0F, 0.0F, pressed);
        break;
    case Qt::Key_D:
        viewModel_.setMovementPressed(PlayerId::one, 1.0F, 0.0F, pressed);
        break;
    case Qt::Key_Up:
        viewModel_.setMovementPressed(PlayerId::two, 0.0F, -1.0F, pressed);
        break;
    case Qt::Key_Down:
        viewModel_.setMovementPressed(PlayerId::two, 0.0F, 1.0F, pressed);
        break;
    case Qt::Key_Left:
        viewModel_.setMovementPressed(PlayerId::two, -1.0F, 0.0F, pressed);
        break;
    case Qt::Key_Right:
        viewModel_.setMovementPressed(PlayerId::two, 1.0F, 0.0F, pressed);
        break;
    default:
        break;
    }
}

void MainWindow::handleActionKey(int key, bool pressed)
{
    switch (key) {
    case Qt::Key_Q:
        viewModel_.setBossSkillPressed(PlayerId::one, 0, pressed);
        break;
    case Qt::Key_E:
        viewModel_.setBossSkillPressed(PlayerId::one, 1, pressed);
        break;
    case Qt::Key_F:
        viewModel_.setBossSkillPressed(PlayerId::one, 2, pressed);
        break;
    case Qt::Key_P:
        if (pressed) {
            viewModel_.togglePause();
        }
        break;
    case Qt::Key_R:
        if (pressed) {
            viewModel_.restart();
        }
        break;
    default:
        break;
    }
}

}  // namespace shooter
