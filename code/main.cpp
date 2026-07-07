#include <windows.h>

#include "app/GameApp.h"

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int command_show)
{
    GameApp app(instance);
    if (!app.initialize(command_show)) {
        MessageBoxW(nullptr, L"Failed to initialize Stickman Badminton.", L"Error", MB_ICONERROR | MB_OK);
        return 1;
    }

    return app.run();
}
