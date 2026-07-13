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
    QObject::connect(&gameLoop, &GameLoop::frameAdvanced, &sessionViewModel, &GameSessionViewModel::advanceFrame);

    window.setSceneAccessor([&sceneViewModel]() {
        return sceneViewModel.scene();
    });
    window.setArenaSizeAccessor([&sceneViewModel]() {
        return sceneViewModel.arenaSize();
    });
    window.setWindowTitleAccessor([&hudViewModel]() {
        return hudViewModel.windowTitle();
    });
    window.setStatusMessageAccessor([&hudViewModel]() {
        return hudViewModel.statusMessage();
    });
    QObject::connect(&window, &MainWindow::playerInputRequested, &sessionViewModel, &GameSessionViewModel::applyPlayerInput);
    QObject::connect(&window, &MainWindow::pauseRequested, &sessionViewModel, &GameSessionViewModel::togglePause);
    QObject::connect(&window, &MainWindow::restartRequested, &sessionViewModel, &GameSessionViewModel::restart);

    QObject::connect(&sceneViewModel, &GameSceneViewModel::sceneChanged, &window, &MainWindow::refreshScene);
    QObject::connect(&sceneViewModel, &GameSceneViewModel::arenaSizeChanged, &window, &MainWindow::refreshArenaSize);
    QObject::connect(&hudViewModel, &GameHudViewModel::windowTitleChanged, &window, &MainWindow::refreshHud);
    QObject::connect(&hudViewModel, &GameHudViewModel::statusMessageChanged, &window, &MainWindow::refreshHud);

    window.refreshScene();
    window.refreshArenaSize();
    window.refreshHud();

    window.show();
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
