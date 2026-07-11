#include "viewmodel/GameHudViewModel.h"

#include "viewmodel/GameSessionViewModel.h"

namespace shooter {

GameHudViewModel::GameHudViewModel(
    GameSessionViewModel& sessionViewModel,
    QObject* parent)
    : QObject(parent)
    , sessionViewModel_(sessionViewModel)
{
    refreshFromSession();

    connect(&sessionViewModel_, &GameSessionViewModel::hudChanged, this, [this]() {
        refreshFromSession();
    });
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

void GameHudViewModel::refreshFromSession()
{
    const HudSnapshot& hud = sessionViewModel_.hud();
    const GamePhase phase = hud.phase;
    const bool newPaused = phase == GamePhase::paused;
    const QString newStatusMessage = QString("%1P2: Arrows Move | Mouse Aim | Left Click Shoot | P Pause | R Restart | Time: %2 | Projectiles: %3")
        .arg(newPaused ? "Paused | " : "")
        .arg(hud.elapsedSeconds, 0, 'f', 1)
        .arg(hud.projectileCount);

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
