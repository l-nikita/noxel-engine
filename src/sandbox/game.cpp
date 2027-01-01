#include "game.hpp"
#include "client/sandboxclient.hpp"
#include "server/sandboxserver.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void Game::Initialize()
    {
        StartServer( std::make_unique<SandboxServer>() );
        Connect( std::make_unique<SandboxClient>() );
    }
}
