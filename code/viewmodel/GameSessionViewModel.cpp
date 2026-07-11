#include "viewmodel/GameSessionViewModel.h"

namespace shooter {

GameSessionViewModel::GameSessionViewModel(
    GameModel* model,
    QObject* parent)
    : QObject(parent)
    , model_(model)
{
    if (model_ != nullptr) {
        model_->addObserver(this);
        arenaSize_ = QSizeF(model_->config().arenaWidth, model_->config().arenaHeight);
    }

    refreshState();
}

GameSessionViewModel::~GameSessionViewModel()
{
    if (model_ != nullptr) {
        model_->removeObserver(this);
    }
}

const GameSnapshot* GameSessionViewModel::scene() const
{
    return &scene_;
}

const HudSnapshot* GameSessionViewModel::hud() const
{
    return &hud_;
}

const QSizeF* GameSessionViewModel::arenaSize() const
{
    return &arenaSize_;
}

void GameSessionViewModel::advanceFrame(float deltaSeconds)
{
    if (model_ != nullptr) {
        model_->tick(deltaSeconds);
    }
}

void GameSessionViewModel::applyPlayerInput(const PlayerInput* input)
{
    if (model_ == nullptr || input == nullptr) {
        return;
    }

    model_->setPlayerInput(PlayerId::two, *input);
}

void GameSessionViewModel::togglePause()
{
    if (model_ == nullptr) {
        return;
    }

    if (model_->phase() == GamePhase::paused) {
        model_->resume();
    } else {
        model_->pause();
    }
}

void GameSessionViewModel::restart()
{
    if (model_ != nullptr) {
        model_->restart();
    }
}

void GameSessionViewModel::onModelChanged()
{
    refreshState();
}

void GameSessionViewModel::refreshState()
{
    if (model_ == nullptr) {
        const bool hadArenaSize = !arenaSize_.isEmpty();
        scene_ = GameSnapshot {};
        hud_ = HudSnapshot {};
        arenaSize_ = QSizeF {};
        emit sceneChanged();
        emit hudChanged();
        if (hadArenaSize) {
            emit arenaSizeChanged();
        }
        return;
    }

    const QSizeF nextArenaSize(model_->config().arenaWidth, model_->config().arenaHeight);
    const bool arenaSizeActuallyChanged = arenaSize_ != nextArenaSize;
    scene_ = model_->snapshot();
    hud_ = scene_.hud;
    arenaSize_ = nextArenaSize;

    emit sceneChanged();
    emit hudChanged();
    if (arenaSizeActuallyChanged) {
        emit arenaSizeChanged();
    }
}

}  // namespace shooter
