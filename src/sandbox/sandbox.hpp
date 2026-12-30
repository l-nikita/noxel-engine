#pragma once

#include "game/networkedgame.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    // Purpose: Demo scene for testing the engine
    //-----------------------------------------------------------------------------
    class Sandbox final : public game::NetworkedGame
    {
    public:
        void Initialize() override;
    };
}
