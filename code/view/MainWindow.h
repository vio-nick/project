#pragma once

#include <QMainWindow>
#include <QPointF>

#include "common/Types.h"
#include "view/ViewBindings.h"

namespace shooter {

class GameWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    // 属性绑定入口：窗口不复制 ViewModel 数据，只保留用于显示的只读属性。
    void setScene(SceneProperty scene);
    void setArenaSize(ArenaSizeProperty arenaSize);
    void setWindowTitleProperty(TextProperty windowTitle);
    void setStatusMessage(TextProperty statusMessage);
public slots:
    // 通信回调：收到 ViewModel 的变更通知后，重新读取已经绑定的属性并刷新界面。
    void refreshScene();
    void refreshArenaSize();
    void refreshHud();

signals:
    // 命令绑定出口：把 View 收集到的用户操作发送给 ViewModel 执行。
    void playerInputRequested(PlayerId id, const PlayerInput& input);
    void bossAbilityRequested(BossAbility ability);
    void finalDialogueContinueRequested();
    void stageSelectionRequested(GameStage stage);
    void pauseRequested();
    void restartRequested();
protected:

    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private:
    struct InputState {
        bool moveUp {false};
        bool moveDown {false};
        bool moveLeft {false};
        bool moveRight {false};
        bool firing {false};
        Vec2* aimDirectionPtr {nullptr};
    };

    void syncPlayerInput(PlayerId id);
    void handleMovementKey(int key, bool pressed);
    void handleActionKey(int key, bool pressed);
    void updateAimDirectionFromWorldPosition(const QPointF* worldPosition);

    GameWidget* gameWidget_ {nullptr};
    SceneProperty scene_ {nullptr};
    TextProperty windowTitle_ {nullptr};
    TextProperty statusMessage_ {nullptr};
    Vec2 playerTwoAimDirection_ {1.0F, 0.0F};
    InputState playerOneInputState_ {};
    InputState playerTwoInputState_ {.aimDirectionPtr = &playerTwoAimDirection_};
};

}  // namespace shooter
