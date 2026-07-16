#include "viewmodel/GameSessionViewModel.h"

namespace shooter {

GameSessionViewModel::GameSessionViewModel(
    GameModel* model,
    QObject* parent)
    : QObject(parent)
    , model_(model)
{
    if (model_ != nullptr) {
        // 模型变化后立即更新缓存快照，并通过信号通知各个界面 ViewModel。
        connect(model_, &GameModel::stateChanged, this, &GameSessionViewModel::onModelChanged);
        arenaSize_ = QSizeF(model_->config().arenaWidth, model_->config().arenaHeight);
    }

    refreshState();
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

void GameSessionViewModel::applyPlayerInput(PlayerId id, const PlayerInput& input)
{
    if (model_ == nullptr) {
        return;
    }

    model_->setPlayerInput(id, input);
}

void GameSessionViewModel::activateBossAbility(BossAbility ability)
{
    if (model_ != nullptr) {
        model_->activateBossAbility(ability);
    }
}

void GameSessionViewModel::continueFinalDialogue()
{
    if (model_ != nullptr) {
        model_->continueFinalDialogue();
    }
}

void GameSessionViewModel::selectStage(GameStage stage)
{
    if (model_ != nullptr) {
        model_->selectStage(stage);
    }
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
    // View 只读取快照，避免在绘制期间直接依赖会继续变化的模型状态。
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
