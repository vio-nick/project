#pragma once

#include <windows.h>

#include "../view/GameWindow.h"

class GameApp
{
public:
    explicit GameApp(HINSTANCE instance) noexcept;

    bool initialize(int command_show);
    int run();

private:
    HINSTANCE m_instance {};
    GameViewModel m_view_model;
    GameWindow m_window;
};
