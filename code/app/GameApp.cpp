#include "app/GameApp.h"

#include <cstring>

#include <QApplication>
#include <QTimer>

#include "app/GameLoop.h"
#include "model/GameModel.h"
#include "view/MainWindow.h"
#include "viewmodel/GameHudViewModel.h"
#include "viewmodel/GameSceneViewModel.h"
#include "viewmodel/GameSessionViewModel.h"

namespace shooter {

int GameApp::run(int argc, char* argv[])
{
    QApplication app(argc, argv);

    GameModel model {};
    GameSessionViewModel sessionViewModel(&model);
    GameSceneViewModel sceneViewModel(&sessionViewModel);
    GameHudViewModel hudViewModel(&sessionViewModel);
    GameLoop gameLoop {};
    MainWindow window {};

    // 通信机制：每帧信号通知会话 ViewModel 推进 Model。
    QObject::connect(&gameLoop, &GameLoop::frameAdvanced, &sessionViewModel, &GameSessionViewModel::advanceFrame);

    // 属性绑定：把各 ViewModel 的只读属性交给 View；这些调用本身不触发重绘。
    window.setScene(sceneViewModel.scene());
    window.setArenaSize(sceneViewModel.arenaSize());
    window.setWindowTitleProperty(hudViewModel.windowTitle());
    window.setStatusMessage(hudViewModel.statusMessage());

    // 命令绑定：将 View 的用户操作连接到 ViewModel 命令，View 不直接修改 Model。
    QObject::connect(&window, &MainWindow::playerInputRequested, &sessionViewModel, &GameSessionViewModel::applyPlayerInput);
    QObject::connect(&window, &MainWindow::bossAbilityRequested, &sessionViewModel, &GameSessionViewModel::activateBossAbility);
    QObject::connect(&window, &MainWindow::finalDialogueContinueRequested, &sessionViewModel, &GameSessionViewModel::continueFinalDialogue);
    QObject::connect(&window, &MainWindow::stageSelectionRequested, &sessionViewModel, &GameSessionViewModel::selectStage);
    QObject::connect(&window, &MainWindow::pauseRequested, &sessionViewModel, &GameSessionViewModel::togglePause);
    QObject::connect(&window, &MainWindow::restartRequested, &sessionViewModel, &GameSessionViewModel::restart);

    // 状态通信：ViewModel 发出“属性已变”的通知，View 随后读取已绑定属性并局部刷新。
    QObject::connect(&sceneViewModel, &GameSceneViewModel::sceneChanged, &window, &MainWindow::refreshScene);
    QObject::connect(&sceneViewModel, &GameSceneViewModel::arenaSizeChanged, &window, &MainWindow::refreshArenaSize);
    QObject::connect(&hudViewModel, &GameHudViewModel::statusMessageChanged, &window, &MainWindow::refreshHud);
    QObject::connect(&hudViewModel, &GameHudViewModel::pausedChanged, &window, &MainWindow::refreshHud);

    window.refreshScene();
    window.refreshArenaSize();
    window.refreshHud();

    window.show();
    QTimer::singleShot(0, &window, [&window]() {
        window.showNormal();
        window.raise();
        window.activateWindow();
    });
    gameLoop.start();

    for (int index = 1; index < argc; ++index) {
        if (std::strcmp(argv[index], "--smoke") == 0) {
            QTimer::singleShot(200, &app, &QApplication::quit);
            break;
        }
    }

    return app.exec();
}

}  // namespace shooter
