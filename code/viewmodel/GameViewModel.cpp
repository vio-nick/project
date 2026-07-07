#include "GameViewModel.h"

#include <algorithm>
#include <windows.h>

GameViewModel::GameViewModel() = default;

void GameViewModel::tick()
{
    InputFrame current = capture_input();

    InputFrame previous {};
    previous.left_player.move_left = m_previous_keys['A'];
    previous.left_player.move_right = m_previous_keys['D'];
    previous.left_player.jump = m_previous_keys['W'];
    previous.left_player.hit = m_previous_keys['S'];
    previous.right_player.move_left = m_previous_keys[VK_LEFT];
    previous.right_player.move_right = m_previous_keys[VK_RIGHT];
    previous.right_player.jump = m_previous_keys[VK_UP];
    previous.right_player.hit = m_previous_keys[VK_DOWN];
    previous.reset = m_previous_keys['R'];

    m_model.update(1.0F / 60.0F, current, previous);
    m_previous_keys = m_current_keys;
}

void GameViewModel::set_key_state(std::uint32_t virtual_key, bool pressed)
{
    if (virtual_key < kKeyCount) {
        m_current_keys[virtual_key] = pressed;
    }
}

void GameViewModel::clear_keys()
{
    std::fill(m_current_keys.begin(), m_current_keys.end(), false);
    std::fill(m_previous_keys.begin(), m_previous_keys.end(), false);
}

InputFrame GameViewModel::capture_input() const noexcept
{
    InputFrame frame {};
    frame.left_player.move_left = m_current_keys['A'];
    frame.left_player.move_right = m_current_keys['D'];
    frame.left_player.jump = m_current_keys['W'];
    frame.left_player.hit = m_current_keys['S'];
    frame.right_player.move_left = m_current_keys[VK_LEFT];
    frame.right_player.move_right = m_current_keys[VK_RIGHT];
    frame.right_player.jump = m_current_keys[VK_UP];
    frame.right_player.hit = m_current_keys[VK_DOWN];
    frame.reset = m_current_keys['R'];
    return frame;
}
