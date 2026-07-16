#pragma once

#include <QObject>
#include <QSizeF>

#include "common/GameSnapshot.h"
#include "common/Types.h"
#include "model/GameModel.h"

namespace shooter {

// 将可变的 GameModel 状态整理为界面可直接读取的快照。
class GameSessionViewModel : public QObject {
    Q_OBJECT

public:
    GameSessionViewModel(
        GameModel* model,
        QObject* parent = nullptr);
    ~GameSessionViewModel() override = default;

    const GameSnapshot* scene() const;
    const HudSnapshot* hud() const;
    const QSizeF* arenaSize() const;

public slots:
    // 命令绑定的接收端：由 View 发出的输入、暂停和重开请求驱动 Model。
    void advanceFrame(float deltaSeconds);
    void applyPlayerInput(PlayerId id, const PlayerInput& input);
    void activateBossAbility(BossAbility ability);
    void continueFinalDialogue();
    void selectStage(GameStage stage);
    void togglePause();
    void restart();

    void onModelChanged();

signals:
    // 状态通信：ViewModel 只通知“数据已变”，View 再通过属性访问器读取最新快照。
    void sceneChanged();
    void hudChanged();
    void arenaSizeChanged();

private:
    void refreshState();

    GameModel* model_ {nullptr};
    GameSnapshot scene_ {};
    HudSnapshot hud_ {};
    QSizeF arenaSize_ {};
};

}  // namespace shooter
