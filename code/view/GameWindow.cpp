#include "GameWindow.h"

#include <string>

namespace
{
void fill_rect_color(HDC device_context, const RECT& rect, COLORREF color)
{
    const HBRUSH brush = CreateSolidBrush(color);
    FillRect(device_context, &rect, brush);
    DeleteObject(brush);
}
}

constexpr wchar_t GameWindow::kWindowClassName[];

GameWindow::GameWindow(GameViewModel& view_model) noexcept
    : m_view_model(view_model)
{
}

bool GameWindow::create(HINSTANCE instance, int command_show)
{
    m_instance = instance;

    WNDCLASSEXW window_class {};
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = &GameWindow::window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    window_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    window_class.lpszClassName = kWindowClassName;

    if (RegisterClassExW(&window_class) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }

    const GameSnapshot& snapshot = m_view_model.snapshot();
    RECT desired_rect { 0, 0, snapshot.world_width, snapshot.world_height };
    AdjustWindowRect(&desired_rect, WS_OVERLAPPEDWINDOW, FALSE);

    m_window = CreateWindowExW(
        0,
        kWindowClassName,
        L"Stickman Badminton MVVM",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX & ~WS_THICKFRAME,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        desired_rect.right - desired_rect.left,
        desired_rect.bottom - desired_rect.top,
        nullptr,
        nullptr,
        instance,
        this);

    if (m_window == nullptr) {
        return false;
    }

    ShowWindow(m_window, command_show);
    UpdateWindow(m_window);
    SetTimer(m_window, kFrameTimerId, 16, nullptr);
    return true;
}

LRESULT CALLBACK GameWindow::window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_NCCREATE) {
        auto* create_struct = reinterpret_cast<CREATESTRUCTW*>(lparam);
        auto* self = static_cast<GameWindow*>(create_struct->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_window = window;
    }

    auto* self = reinterpret_cast<GameWindow*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (self != nullptr) {
        return self->handle_message(message, wparam, lparam);
    }

    return DefWindowProcW(window, message, wparam, lparam);
}

LRESULT GameWindow::handle_message(UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_TIMER:
        m_view_model.tick();
        InvalidateRect(m_window, nullptr, FALSE);
        return 0;
    case WM_KEYDOWN:
        m_view_model.set_key_state(static_cast<std::uint32_t>(wparam), true);
        return 0;
    case WM_KEYUP:
        m_view_model.set_key_state(static_cast<std::uint32_t>(wparam), false);
        return 0;
    case WM_KILLFOCUS:
        m_view_model.clear_keys();
        return 0;
    case WM_PAINT:
        paint_scene();
        return 0;
    case WM_DESTROY:
        KillTimer(m_window, kFrameTimerId);
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }

    return DefWindowProcW(m_window, message, wparam, lparam);
}

void GameWindow::paint_scene()
{
    PAINTSTRUCT paint_struct {};
    HDC window_dc = BeginPaint(m_window, &paint_struct);

    RECT client_rect {};
    GetClientRect(m_window, &client_rect);

    HDC memory_dc = CreateCompatibleDC(window_dc);
    HBITMAP bitmap = CreateCompatibleBitmap(window_dc, client_rect.right, client_rect.bottom);
    HGDIOBJ old_bitmap = SelectObject(memory_dc, bitmap);

    draw_background(memory_dc, client_rect);
    draw_court(memory_dc);
    draw_player(memory_dc, m_view_model.snapshot().left_player, RGB(231, 84, 128));
    draw_player(memory_dc, m_view_model.snapshot().right_player, RGB(72, 125, 255));
    draw_shuttle(memory_dc);
    draw_hud(memory_dc);

    BitBlt(window_dc, 0, 0, client_rect.right, client_rect.bottom, memory_dc, 0, 0, SRCCOPY);

    SelectObject(memory_dc, old_bitmap);
    DeleteObject(bitmap);
    DeleteDC(memory_dc);
    EndPaint(m_window, &paint_struct);
}

void GameWindow::draw_background(HDC device_context, const RECT& client_rect) const
{
    RECT sky_rect = client_rect;
    sky_rect.bottom = static_cast<LONG>(m_view_model.snapshot().ground_y);
    fill_rect_color(device_context, sky_rect, RGB(235, 246, 255));

    RECT stripe_rect = sky_rect;
    stripe_rect.top = 0;
    stripe_rect.bottom = 160;
    fill_rect_color(device_context, stripe_rect, RGB(197, 230, 255));

    RECT ground_rect = client_rect;
    ground_rect.top = static_cast<LONG>(m_view_model.snapshot().ground_y);
    fill_rect_color(device_context, ground_rect, RGB(191, 226, 167));
}

void GameWindow::draw_court(HDC device_context) const
{
    const GameSnapshot& snapshot = m_view_model.snapshot();

    HPEN court_pen = CreatePen(PS_SOLID, 4, RGB(255, 255, 255));
    HPEN old_pen = static_cast<HPEN>(SelectObject(device_context, court_pen));
    HGDIOBJ old_brush = SelectObject(device_context, GetStockObject(NULL_BRUSH));

    Rectangle(device_context, 80, static_cast<int>(snapshot.ground_y) - 2, snapshot.world_width - 80, static_cast<int>(snapshot.ground_y) + 2);
    MoveToEx(device_context, static_cast<int>(snapshot.net_x), static_cast<int>(snapshot.net_top_y), nullptr);
    LineTo(device_context, static_cast<int>(snapshot.net_x), static_cast<int>(snapshot.ground_y));

    HPEN net_pen = CreatePen(PS_SOLID, 16, RGB(219, 233, 240));
    SelectObject(device_context, net_pen);
    MoveToEx(device_context, static_cast<int>(snapshot.net_x), static_cast<int>(snapshot.net_top_y), nullptr);
    LineTo(device_context, static_cast<int>(snapshot.net_x), static_cast<int>(snapshot.ground_y));

    SelectObject(device_context, old_pen);
    SelectObject(device_context, old_brush);
    DeleteObject(net_pen);
    DeleteObject(court_pen);
}

void GameWindow::draw_player(HDC device_context, const PlayerState& player, COLORREF color) const
{
    const int foot_x = static_cast<int>(player.position.x);
    const int foot_y = static_cast<int>(player.position.y);
    const int head_radius = 18;
    const int body_top = foot_y - 132;
    const int head_center_y = body_top + head_radius;
    const int shoulder_y = foot_y - 98;
    const int hip_y = foot_y - 50;
    const int direction = player.side == CourtSide::Left ? 1 : -1;

    HPEN pen = CreatePen(PS_SOLID, 5, color);
    HGDIOBJ old_pen = SelectObject(device_context, pen);
    HGDIOBJ old_brush = SelectObject(device_context, GetStockObject(NULL_BRUSH));

    Ellipse(device_context, foot_x - head_radius, body_top, foot_x + head_radius, body_top + head_radius * 2);
    MoveToEx(device_context, foot_x, body_top + head_radius * 2, nullptr);
    LineTo(device_context, foot_x, hip_y);

    MoveToEx(device_context, foot_x, shoulder_y, nullptr);
    LineTo(device_context, foot_x - 24, shoulder_y + 28);
    MoveToEx(device_context, foot_x, shoulder_y, nullptr);
    LineTo(device_context, foot_x + direction * 42, shoulder_y + 6);

    MoveToEx(device_context, foot_x, hip_y, nullptr);
    LineTo(device_context, foot_x - 24, foot_y);
    MoveToEx(device_context, foot_x, hip_y, nullptr);
    LineTo(device_context, foot_x + 24, foot_y);

    const int racket_center_x = foot_x + direction * 62;
    const int racket_center_y = head_center_y + 28;
    Ellipse(device_context, racket_center_x - 22, racket_center_y - 30, racket_center_x + 22, racket_center_y + 10);
    MoveToEx(device_context, foot_x + direction * 42, shoulder_y + 6, nullptr);
    LineTo(device_context, racket_center_x, racket_center_y + 10);

    SelectObject(device_context, old_pen);
    SelectObject(device_context, old_brush);
    DeleteObject(pen);
}

void GameWindow::draw_shuttle(HDC device_context) const
{
    const ShuttleState& shuttle = m_view_model.snapshot().shuttle;
    const int x = static_cast<int>(shuttle.position.x);
    const int y = static_cast<int>(shuttle.position.y);

    HBRUSH shuttle_brush = CreateSolidBrush(RGB(255, 255, 255));
    HGDIOBJ old_brush = SelectObject(device_context, shuttle_brush);
    HPEN shuttle_pen = CreatePen(PS_SOLID, 2, RGB(56, 56, 56));
    HGDIOBJ old_pen = SelectObject(device_context, shuttle_pen);

    Ellipse(device_context, x - 8, y - 8, x + 8, y + 8);
    MoveToEx(device_context, x - 6, y - 3, nullptr);
    LineTo(device_context, x - 14, y - 18);
    MoveToEx(device_context, x, y - 5, nullptr);
    LineTo(device_context, x, y - 20);
    MoveToEx(device_context, x + 6, y - 3, nullptr);
    LineTo(device_context, x + 14, y - 18);

    SelectObject(device_context, old_pen);
    SelectObject(device_context, old_brush);
    DeleteObject(shuttle_pen);
    DeleteObject(shuttle_brush);
}

void GameWindow::draw_hud(HDC device_context) const
{
    const GameSnapshot& snapshot = m_view_model.snapshot();

    SetBkMode(device_context, TRANSPARENT);
    SetTextColor(device_context, RGB(28, 39, 64));

    draw_centered_text(
        device_context,
        18,
        "Player 1 " + std::to_string(snapshot.left_score) + " : " + std::to_string(snapshot.right_score) + " Player 2",
        44,
        28);

    draw_centered_text(device_context, 64, snapshot.status_text, 34, 18);
    draw_centered_text(device_context, 96, snapshot.control_text, 28, 15);

    if (snapshot.match_over) {
        RECT overlay { 0, 0, snapshot.world_width, snapshot.world_height };
        HBRUSH overlay_brush = CreateSolidBrush(RGB(255, 255, 255));
        FrameRect(device_context, &overlay, overlay_brush);
        DeleteObject(overlay_brush);
    }
}

void GameWindow::draw_centered_text(
    HDC device_context,
    int top,
    const std::string& text,
    int height,
    int font_size) const
{
    RECT text_rect { 0, top, m_view_model.snapshot().world_width, top + height };
    HFONT font = CreateFontA(
        font_size,
        0,
        0,
        0,
        FW_BOLD,
        FALSE,
        FALSE,
        FALSE,
        ANSI_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE,
        "Segoe UI");
    HGDIOBJ old_font = SelectObject(device_context, font);
    DrawTextA(device_context, text.c_str(), -1, &text_rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(device_context, old_font);
    DeleteObject(font);
}
