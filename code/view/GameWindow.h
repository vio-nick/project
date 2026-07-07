#pragma once

#include <windows.h>

#include "../viewmodel/GameViewModel.h"

class GameWindow
{
public:
    explicit GameWindow(GameViewModel& view_model) noexcept;

    bool create(HINSTANCE instance, int command_show);
    HWND handle() const noexcept
    {
        return m_window;
    }

private:
    static constexpr wchar_t kWindowClassName[] = L"StickmanBadmintonWindow";
    static constexpr UINT_PTR kFrameTimerId = 1;

    static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

    LRESULT handle_message(UINT message, WPARAM wparam, LPARAM lparam);
    void paint_scene();
    void draw_background(HDC device_context, const RECT& client_rect) const;
    void draw_court(HDC device_context) const;
    void draw_player(HDC device_context, const PlayerState& player, COLORREF color) const;
    void draw_shuttle(HDC device_context) const;
    void draw_hud(HDC device_context) const;
    void draw_centered_text(HDC device_context, int top, const std::string& text, int height, int font_size) const;

private:
    GameViewModel& m_view_model;
    HINSTANCE m_instance {};
    HWND m_window {};
};
