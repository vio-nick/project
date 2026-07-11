#include "viewmodel/GameSceneViewModel.h"

namespace shooter {

GameSceneViewModel::GameSceneViewModel(QObject* parent)
    : QObject(parent)
{
}

const GameSnapshot& GameSceneViewModel::scene() const
{
    return scene_;
}

QSizeF GameSceneViewModel::arenaSize() const
{
    return arenaSize_;
}

void GameSceneViewModel::setScene(const GameSnapshot& scene)
{
    scene_ = scene;
    emit sceneChanged();
}

void GameSceneViewModel::setArenaSize(const QSizeF& arenaSize)
{
    if (arenaSize_ == arenaSize) {
        return;
    }

    arenaSize_ = arenaSize;
    emit arenaSizeChanged();
}

}  // namespace shooter
