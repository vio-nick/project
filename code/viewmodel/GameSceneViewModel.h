#pragma once

#include <QObject>
#include <QSizeF>

#include "common/GameSnapshot.h"

namespace shooter {

class GameSessionViewModel;

class GameSceneViewModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(QSizeF arenaSize READ arenaSize NOTIFY arenaSizeChanged)

public:
    GameSceneViewModel(
        GameSessionViewModel& sessionViewModel,
        QObject* parent = nullptr);

    const GameSnapshot& scene() const;
    QSizeF arenaSize() const;

signals:
    void sceneChanged();
    void arenaSizeChanged();

private:
    void refreshScene();
    void refreshArenaSize();

    GameSessionViewModel& sessionViewModel_;
    GameSnapshot scene_ {};
    QSizeF arenaSize_ {};
};

}  // namespace shooter
