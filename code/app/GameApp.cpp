#include "app/GameApp.h"

#include <cstring>

#include <QTimer>

#include "view/MainWindow.h"

namespace shooter {

int GameApp::run(int argc, char* argv[])
{
    QApplication app(argc, argv);
    MainWindow window {};
    window.show();

    for (int index = 1; index < argc; ++index) {
        if (std::strcmp(argv[index], "--smoke") == 0) {
            QTimer::singleShot(200, &app, &QApplication::quit);
            break;
        }
    }

    return app.exec();
}

}  // namespace shooter
