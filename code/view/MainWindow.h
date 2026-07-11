#pragma once

#include <QMainWindow>

namespace shooter {

class GameHudViewModel;
class GameSceneViewModel;
class GameSessionViewModel;
class GameWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(
        GameSceneViewModel* sceneViewModel,
        GameHudViewModel* hudViewModel,
        GameSessionViewModel* sessionViewModel,
        QWidget* parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private:
    void bindViewModels();
    void handleMovementKey(int key, bool pressed);
    void handleActionKey(int key, bool pressed);

    GameSceneViewModel* sceneViewModel_ {nullptr};
    GameHudViewModel* hudViewModel_ {nullptr};
    GameSessionViewModel* sessionViewModel_ {nullptr};
    GameWidget* gameWidget_ {nullptr};
};

}  // namespace shooter
