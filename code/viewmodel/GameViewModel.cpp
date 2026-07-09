#include "viewmodel/GameViewModel.h"

#include <algorithm>

namespace shooter {

namespace {

std::size_t indexForPlayer(PlayerId id)
{
    return id == PlayerId::one ? 0U : 1U;
}

GameConfig createDemoConfig()
{
    GameConfig config {};
    config.arenaWidth = 960.0F;
    config.arenaHeight = 540.0F;
    config.enableSecondPlayer = true;
    return config;
}

}  // namespace

GameViewModel::GameViewModel(QObject* parent)
    : GameViewModel(createDemoConfig(), parent)
{
}

GameViewModel::GameViewModel(GameConfig config, QObject* parent)
    : QObject(parent)
    , model_(config)
{
    syncSnapshot();
}

const GameSnapshot& GameViewModel::snapshot() const
{
    return snapshot_;
}

void GameViewModel::tick(float deltaSeconds)
{
    if (paused_) {
        return;
    }

    model_.tick(deltaSeconds);
    syncSnapshot();
    emit snapshotChanged();
}

void GameViewModel::setMovementPressed(PlayerId id, float x, float y, bool pressed)
{
    PlayerInput& input = inputs_[indexForPlayer(id)];
    input.moveX = pressed ? x : (input.moveX == x ? 0.0F : input.moveX);
    input.moveY = pressed ? y : (input.moveY == y ? 0.0F : input.moveY);
    pushInput(id);
}

void GameViewModel::setFiring(PlayerId id, bool firing)
{
    PlayerInput& input = inputs_[indexForPlayer(id)];
    input.firing = firing;
    pushInput(id);
}

void GameViewModel::togglePause()
{
    if (snapshot_.hud.phase == GamePhase::victory || snapshot_.hud.phase == GamePhase::defeat) {
        return;
    }

    paused_ = !paused_;
    syncSnapshot();
    emit snapshotChanged();
}

void GameViewModel::restart()
{
    paused_ = false;
    inputs_.fill(PlayerInput {});
    model_.restart();
    syncSnapshot();
    emit snapshotChanged();
}

void GameViewModel::pushInput(PlayerId id)
{
    model_.setPlayerInput(id, inputs_[indexForPlayer(id)]);
}

void GameViewModel::syncSnapshot()
{
    snapshot_ = model_.snapshot();
    if (paused_ && snapshot_.hud.phase != GamePhase::victory && snapshot_.hud.phase != GamePhase::defeat) {
        snapshot_.hud.phase = GamePhase::paused;
    }
}

}  // namespace shooter
