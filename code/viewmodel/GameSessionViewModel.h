#pragma once

#include <QObject>
#include <QSizeF>

#include "common/GameSnapshot.h"
#include "common/Types.h"
#include "model/GameModel.h"

namespace shooter {

class GameSessionViewModel : public QObject, public GameModelObserver {
    Q_OBJECT

public:
    GameSessionViewModel(
        GameModel* model,
        QObject* parent = nullptr);
    ~GameSessionViewModel() override;

    const GameSnapshot* scene() const;
    const HudSnapshot* hud() const;
    const QSizeF* arenaSize() const;

signals:
    void sceneChanged();
    void hudChanged();
    void arenaSizeChanged();

public slots:
    void advanceFrame(float deltaSeconds);

public:
    void applyPlayerInput(const PlayerInput* input);
    void togglePause();
    void restart();

    void onModelChanged() override;

private:
    void refreshState();

    GameModel* model_ {nullptr};
    GameSnapshot scene_ {};
    HudSnapshot hud_ {};
    QSizeF arenaSize_ {};
};

}  // namespace shooter
