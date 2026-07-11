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
    GameSessionViewModel sessionViewModel(model);
    GameSceneViewModel sceneViewModel(sessionViewModel);
    GameHudViewModel hudViewModel(sessionViewModel);
    GameLoop gameLoop {};
    MainWindow window {};
    QObject::connect(&gameLoop, &GameLoop::frameAdvanced, &sessionViewModel, &GameSessionViewModel::advanceFrame);

    QObject::connect(&sceneViewModel, &GameSceneViewModel::sceneChanged, &window, [&window, &sceneViewModel]() {
        window.setScene(sceneViewModel.scene());
    });
    QObject::connect(&sceneViewModel, &GameSceneViewModel::arenaSizeChanged, &window, [&window, &sceneViewModel]() {
        window.setArenaSize(sceneViewModel.arenaSize());
    });
    QObject::connect(&hudViewModel, &GameHudViewModel::windowTitleChanged, &window, [&window, &hudViewModel]() {
        window.setWindowTitleText(hudViewModel.windowTitle());
    });
    QObject::connect(&hudViewModel, &GameHudViewModel::statusMessageChanged, &window, [&window, &hudViewModel]() {
        window.setStatusMessageText(hudViewModel.statusMessage());
    });

    window.setMoveCommand([&sessionViewModel](MoveIntent intent, bool pressed) {
        sessionViewModel.setMoveIntent(intent, pressed);
    });
    window.setAimCommand([&sessionViewModel](Vec2 worldPosition) {
        sessionViewModel.setAimTarget(worldPosition);
    });
    window.setFiringCommand([&sessionViewModel](bool firing) {
        sessionViewModel.setFiring(firing);
    });
    window.setPauseCommand([&sessionViewModel]() {
        sessionViewModel.togglePause();
    });
    window.setRestartCommand([&sessionViewModel]() {
        sessionViewModel.restart();
    });

    window.setArenaSize(sceneViewModel.arenaSize());
    window.setScene(sceneViewModel.scene());
    window.setWindowTitleText(hudViewModel.windowTitle());
    window.setStatusMessageText(hudViewModel.statusMessage());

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
