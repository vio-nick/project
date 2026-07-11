#pragma once

#include <QObject>
#include <QSizeF>

#include "common/GameSnapshot.h"

namespace shooter {

class GameSceneViewModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(QSizeF arenaSize READ arenaSize NOTIFY arenaSizeChanged)

public:
    explicit GameSceneViewModel(QObject* parent = nullptr);

    const GameSnapshot& scene() const;
    QSizeF arenaSize() const;

    void setScene(const GameSnapshot& scene);
    void setArenaSize(const QSizeF& arenaSize);

signals:
    void sceneChanged();
    void arenaSizeChanged();

private:
    GameSnapshot scene_ {};
    QSizeF arenaSize_ {};
};

}  // namespace shooter
