#include "viewmodel/GameSessionViewModel.h"

#include <algorithm>

#include <QSizeF>

#include "viewmodel/GameHudViewModel.h"
#include "viewmodel/GameSceneViewModel.h"

namespace shooter {

GameSessionViewModel::GameSessionViewModel(
    GameModel& model,
    GameSceneViewModel& sceneViewModel,
    GameHudViewModel& hudViewModel,
    QObject* parent)
    : QObject(parent)
    , model_(model)
    , sceneViewModel_(sceneViewModel)
    , hudViewModel_(hudViewModel)
{
    sceneViewModel_.setArenaSize(QSizeF(model_.config().arenaWidth, model_.config().arenaHeight));
    refreshViewModels();
}

void GameSessionViewModel::advanceFrame(float deltaSeconds)
{
    if (!paused_) {
        model_.tick(deltaSeconds);
    }

    refreshViewModels();
}

void GameSessionViewModel::setMoveUpPressed(bool pressed)
{
    inputState_.moveUp = pressed;
    syncModelInput();
}

void GameSessionViewModel::setMoveDownPressed(bool pressed)
{
    inputState_.moveDown = pressed;
    syncModelInput();
}

void GameSessionViewModel::setMoveLeftPressed(bool pressed)
{
    inputState_.moveLeft = pressed;
    syncModelInput();
}

void GameSessionViewModel::setMoveRightPressed(bool pressed)
{
    inputState_.moveRight = pressed;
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
    refreshViewModels();
}

void GameSessionViewModel::restart()
{
    paused_ = false;
    inputState_ = InputState {};
    model_.restart();
    syncModelInput();
    refreshViewModels();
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

void GameSessionViewModel::refreshViewModels()
{
    GameSnapshot scene = model_.snapshot();
    scene.hud.phase = paused_ ? GamePhase::paused : model_.phase();
    sceneViewModel_.setScene(scene);
    hudViewModel_.updateState(scene.hud.phase, scene.hud.elapsedSeconds, scene.hud.projectileCount);
}

}  // namespace shooter
