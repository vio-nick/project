#include "viewmodel/GameSceneViewModel.h"

#include "viewmodel/GameSessionViewModel.h"

namespace shooter {

GameSceneViewModel::GameSceneViewModel(
    GameSessionViewModel* sessionViewModel,
    QObject* parent)
    : QObject(parent)
    , sessionViewModel_(sessionViewModel)
{
    if (sessionViewModel_ != nullptr) {
        connect(sessionViewModel_, &GameSessionViewModel::sceneChanged, this, &GameSceneViewModel::sceneChanged);
        connect(sessionViewModel_, &GameSessionViewModel::arenaSizeChanged, this, &GameSceneViewModel::arenaSizeChanged);
    }
}

const GameSnapshot* GameSceneViewModel::scene() const
{
    return sessionViewModel_ != nullptr ? sessionViewModel_->scene() : nullptr;
}

const QSizeF* GameSceneViewModel::arenaSize() const
{
    return sessionViewModel_ != nullptr ? sessionViewModel_->arenaSize() : nullptr;
}

}  // namespace shooter
