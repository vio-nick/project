#include "viewmodel/GameSceneViewModel.h"

#include "viewmodel/GameSessionViewModel.h"

namespace shooter {

GameSceneViewModel::GameSceneViewModel(
    GameSessionViewModel& sessionViewModel,
    QObject* parent)
    : QObject(parent)
    , sessionViewModel_(sessionViewModel)
{
    refreshArenaSize();
    refreshScene();

    connect(&sessionViewModel_, &GameSessionViewModel::arenaSizeChanged, this, [this]() {
        refreshArenaSize();
    });
    connect(&sessionViewModel_, &GameSessionViewModel::sceneChanged, this, [this]() {
        refreshScene();
    });
}

const GameSnapshot& GameSceneViewModel::scene() const
{
    return scene_;
}

QSizeF GameSceneViewModel::arenaSize() const
{
    return arenaSize_;
}

void GameSceneViewModel::refreshScene()
{
    scene_ = sessionViewModel_.scene();
    emit sceneChanged();
}

void GameSceneViewModel::refreshArenaSize()
{
    const QSizeF arenaSize = sessionViewModel_.arenaSize();
    if (arenaSize_ == arenaSize) {
        return;
    }

    arenaSize_ = arenaSize;
    emit arenaSizeChanged();
}

}  // namespace shooter
