#pragma once

#include "game/server/server.hpp"
#include "shared/level.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class SandboxServer final : public game::Server
    {
    protected:
        void OnStart() override;

        game::Entity& OnPlayerJoin() override;
        void OnPlayerInput( game::Entity& player, const game::PlayerInput& input ) override;

    private:
        Level m_level;
    };
}
