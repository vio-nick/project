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
    GameSceneViewModel sceneViewModel {};
    GameHudViewModel hudViewModel {};
    GameSessionViewModel sessionViewModel(model, sceneViewModel, hudViewModel);
    GameLoop gameLoop {};
    MainWindow window(&sceneViewModel, &hudViewModel, &sessionViewModel);
    QObject::connect(&gameLoop, &GameLoop::frameAdvanced, &sessionViewModel, &GameSessionViewModel::advanceFrame);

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
