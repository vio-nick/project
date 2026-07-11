#include "viewmodel/GameHudViewModel.h"

#include "viewmodel/GameSessionViewModel.h"

namespace shooter {

GameHudViewModel::GameHudViewModel(
    GameSessionViewModel* sessionViewModel,
    QObject* parent)
    : QObject(parent)
    , sessionViewModel_(sessionViewModel)
{
    refreshFromSession();

    if (sessionViewModel_ != nullptr) {
        connect(sessionViewModel_, &GameSessionViewModel::hudChanged, this, [this]() {
            refreshFromSession();
        });
    }
}

const QString* GameHudViewModel::windowTitle() const
{
    return &windowTitle_;
}

const QString* GameHudViewModel::statusMessage() const
{
    return &statusMessage_;
}

bool GameHudViewModel::paused() const
{
    return paused_;
}

void GameHudViewModel::refreshFromSession()
{
    if (sessionViewModel_ == nullptr || sessionViewModel_->hud() == nullptr) {
        if (paused_) {
            paused_ = false;
            emit pausedChanged();
        }
        if (!statusMessage_.isEmpty()) {
            statusMessage_.clear();
            emit statusMessageChanged();
        }
        return;
    }

    const HudSnapshot* hud = sessionViewModel_->hud();
    const bool newPaused = hud->phase == GamePhase::paused;
    const QString newStatusMessage = QString("%1P2: Arrows Move | Mouse Aim | Left Click Shoot | P Pause | R Restart | Time: %2 | Projectiles: %3")
        .arg(newPaused ? "Paused | " : "")
        .arg(hud->elapsedSeconds, 0, 'f', 1)
        .arg(hud->projectileCount);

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
