#include "GameApp.h"

GameApp::GameApp(HINSTANCE instance) noexcept
    : m_instance(instance)
    , m_window(m_view_model)
{
}

bool GameApp::initialize(int command_show)
{
    return m_window.create(m_instance, command_show);
}

int GameApp::run()
{
    MSG message {};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    return static_cast<int>(message.wParam);
}
