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

QSizeF GameViewModel::logicalArenaSize() const
{
    const GameConfig& config = model_.config();
    return QSizeF(config.arenaWidth, config.arenaHeight);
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
    InputState& inputState = inputStates_[indexForPlayer(id)];
    if (x < 0.0F) {
        inputState.moveLeft = pressed;
    } else if (x > 0.0F) {
        inputState.moveRight = pressed;
    }

    if (y < 0.0F) {
        inputState.moveUp = pressed;
    } else if (y > 0.0F) {
        inputState.moveDown = pressed;
    }

    syncInputState(id);
    pushInput(id);
}

void GameViewModel::setFiring(PlayerId id, bool firing)
{
    inputStates_[indexForPlayer(id)].firing = firing;
    syncInputState(id);
    pushInput(id);
}

void GameViewModel::setAimTarget(PlayerId id, Vec2 worldPosition)
{
    const auto playerIt = std::find_if(snapshot_.players.begin(), snapshot_.players.end(), [id](const PlayerSnapshot& player) {
        return player.id == id;
    });
    if (playerIt == snapshot_.players.end()) {
        return;
    }

    inputStates_[indexForPlayer(id)].aimDirection = normalized(worldPosition - playerIt->position);
    syncInputState(id);
    pushInput(id);
}

void GameViewModel::setBossSkillPressed(PlayerId id, int skillIndex, bool pressed)
{
    InputState& inputState = inputStates_[indexForPlayer(id)];
    switch (skillIndex) {
    case 0:
        inputState.primarySkill = pressed;
        break;
    case 1:
        inputState.secondarySkill = pressed;
        break;
    case 2:
        inputState.tertiarySkill = pressed;
        break;
    default:
        return;
    }

    syncInputState(id);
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
    inputStates_.fill(InputState {});
    inputs_.fill(PlayerInput {});
    model_.restart();
    syncSnapshot();
    emit snapshotChanged();
}

void GameViewModel::syncInputState(PlayerId id)
{
    const InputState& inputState = inputStates_[indexForPlayer(id)];
    PlayerInput& input = inputs_[indexForPlayer(id)];
    input.moveX = static_cast<float>(static_cast<int>(inputState.moveRight) - static_cast<int>(inputState.moveLeft));
    input.moveY = static_cast<float>(static_cast<int>(inputState.moveDown) - static_cast<int>(inputState.moveUp));
    input.firing = inputState.firing;
    input.aimDirection = inputState.aimDirection;
    input.primarySkill = inputState.primarySkill;
    input.secondarySkill = inputState.secondarySkill;
    input.tertiarySkill = inputState.tertiarySkill;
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
