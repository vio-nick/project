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
        connect(sessionViewModel_, &GameSessionViewModel::hudChanged, this, &GameHudViewModel::refreshFromSession);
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
    const GameSnapshot* scene = sessionViewModel_->scene();
    const bool newPaused = hud->phase == GamePhase::paused;
    const QString phasePrefix = hud->phase == GamePhase::defeated ? "Defeated | " : (newPaused ? "Paused | " : "");
    int playerOneHealth = 0;
    int playerOneMaxHealth = 0;
    int playerTwoHealth = 0;
    int playerTwoMaxHealth = 0;
    if (scene != nullptr) {
        for (const PlayerSnapshot& player : scene->players) {
            if (player.id == PlayerId::one) {
                playerOneHealth = player.health;
                playerOneMaxHealth = player.maxHealth;
            } else if (player.id == PlayerId::two) {
                playerTwoHealth = player.health;
                playerTwoMaxHealth = player.maxHealth;
            }
        }
    }

    const QString newStatusMessage = QString("%1P1: WASD Auto Fire HP: %2/%3 | P2: Arrows Mouse Aim HP: %4/%5 | P Pause | R Restart | Time: %6 | Enemies: %7 | Defeated: %8")
        .arg(phasePrefix)
        .arg(playerOneHealth)
        .arg(playerOneMaxHealth)
        .arg(playerTwoHealth)
        .arg(playerTwoMaxHealth)
        .arg(hud->elapsedSeconds, 0, 'f', 1)
        .arg(hud->enemyCount)
        .arg(hud->defeatedEnemyCount);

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
