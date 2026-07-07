#pragma once

#include <array>
#include <cstdint>

#include "../model/GameModel.h"

class GameViewModel
{
public:
    GameViewModel();

    void tick();
    void set_key_state(std::uint32_t virtual_key, bool pressed);
    void clear_keys();

    const GameSnapshot& snapshot() const noexcept
    {
        return m_model.snapshot();
    }

private:
    static constexpr std::size_t kKeyCount = 256;

    InputFrame capture_input() const noexcept;

private:
    GameModel m_model;
    std::array<bool, kKeyCount> m_current_keys {};
    std::array<bool, kKeyCount> m_previous_keys {};
};
