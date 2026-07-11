#include "viewmodel/GameHudViewModel.h"

namespace shooter {

GameHudViewModel::GameHudViewModel(QObject* parent)
    : QObject(parent)
{
    updateState(GamePhase::playing, 0.0F, 0);
}

QString GameHudViewModel::windowTitle() const
{
    return windowTitle_;
}

QString GameHudViewModel::statusMessage() const
{
    return statusMessage_;
}

bool GameHudViewModel::paused() const
{
    return paused_;
}

void GameHudViewModel::updateState(GamePhase phase, float elapsedSeconds, int projectileCount)
{
    const bool newPaused = phase == GamePhase::paused;
    const QString newStatusMessage = QString("%1P2: Arrows Move | Mouse Aim | Left Click Shoot | P Pause | R Restart | Time: %2 | Projectiles: %3")
        .arg(newPaused ? "Paused | " : "")
        .arg(elapsedSeconds, 0, 'f', 1)
        .arg(projectileCount);

    if (paused_ != newPaused) {
        paused_ = newPaused;
        emit pausedChanged();
    }

    if (statusMessage_ != newStatusMessage) {
        statusMessage_ = newStatusMessage;
        emit statusMessageChanged();
    }
}

}  // namespace shooter
