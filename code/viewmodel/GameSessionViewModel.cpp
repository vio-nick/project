#include "viewmodel/GameSessionViewModel.h"

namespace shooter {

GameSessionViewModel::GameSessionViewModel(
    GameModel& model,
    QObject* parent)
    : QObject(parent)
    , model_(model)
    , arenaSize_(model_.config().arenaWidth, model_.config().arenaHeight)
{
    refreshState();
}

const GameSnapshot& GameSessionViewModel::scene() const
{
    return scene_;
}

const HudSnapshot& GameSessionViewModel::hud() const
{
    return hud_;
}

QSizeF GameSessionViewModel::arenaSize() const
{
    return arenaSize_;
}

void GameSessionViewModel::advanceFrame(float deltaSeconds)
{
    if (!paused_) {
        model_.tick(deltaSeconds);
    }

    refreshState();
}

void GameSessionViewModel::setMoveIntent(MoveIntent intent, bool pressed)
{
    switch (intent) {
    case MoveIntent::up:
        inputState_.moveUp = pressed;
        break;
    case MoveIntent::down:
        inputState_.moveDown = pressed;
        break;
    case MoveIntent::left:
        inputState_.moveLeft = pressed;
        break;
    case MoveIntent::right:
        inputState_.moveRight = pressed;
        break;
    }
    syncModelInput();
}

void GameSessionViewModel::setAimTarget(Vec2 worldPosition)
{
    if (model_.snapshot().players.empty()) {
        return;
    }

    const Vec2 playerPosition = model_.snapshot().players.front().position;
    const Vec2 aimDirection = normalized(worldPosition - playerPosition);
    if (lengthSquared(aimDirection) > 0.0001F) {
        inputState_.aimDirection = aimDirection;
        syncModelInput();
    }
}

void GameSessionViewModel::setFiring(bool firing)
{
    inputState_.firing = firing;
    syncModelInput();
}

void GameSessionViewModel::togglePause()
{
    paused_ = !paused_;
    refreshState();
}

void GameSessionViewModel::restart()
{
    paused_ = false;
    inputState_ = InputState {};
    model_.restart();
    syncModelInput();
    refreshState();
}

void GameSessionViewModel::syncModelInput()
{
    PlayerInput input {};
    input.moveX = static_cast<float>(static_cast<int>(inputState_.moveRight) - static_cast<int>(inputState_.moveLeft));
    input.moveY = static_cast<float>(static_cast<int>(inputState_.moveDown) - static_cast<int>(inputState_.moveUp));
    input.firing = inputState_.firing;
    input.aimDirection = inputState_.aimDirection;
    model_.setPlayerInput(PlayerId::two, input);
}

void GameSessionViewModel::refreshState()
{
    scene_ = model_.snapshot();
    scene_.hud.phase = paused_ ? GamePhase::paused : model_.phase();
    hud_ = scene_.hud;

    emit sceneChanged();
    emit hudChanged();
}

}  // namespace shooter
