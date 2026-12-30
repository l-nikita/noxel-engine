#pragma once

#include <memory>

#include "engine/iapplication.hpp"
#include "game/client/client.hpp"
#include "game/server/server.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    // Purpose: Runs the server and the client and passes data between them
    //-----------------------------------------------------------------------------
    class NetworkedGame : public IApplication
    {
    public:
        void Shutdown() override;

        void HandleInput() override;
        void FixedUpdate( float dt ) override;
        void Update( float dt ) override;
        void Render() override;

    protected:
        void StartServer( std::unique_ptr<Server> server );

        // TODO: Only connects to the server in this process. Needs an address for real networking
        void Connect( std::unique_ptr<Client> client );

    private:
        std::unique_ptr<Server> m_server;
        std::unique_ptr<Client> m_client;
    };
}
