#pragma once

#include <cstdint>

namespace sandbox
{
    //-----------------------------------------------------------------------------
    // Purpose: Bits for game::PlayerInput::Buttons
    //-----------------------------------------------------------------------------
    enum Buttons : std::uint32_t
    {
        BUTTON_JUMP = 1 << 0,
        BUTTON_USE = 1 << 1,
    };
}
