#include <cassert>
#include <utility>

#include "game/networkedgame.hpp"
#include "engine/iengine.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void NetworkedGame::Shutdown()
    {
        m_client.reset();
        m_server.reset();
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void NetworkedGame::HandleInput()
    {
        if ( m_client )
            m_client->HandleInput();
    }

    void NetworkedGame::FixedUpdate( float dt )
    {
        if ( !m_server )
            return;

        if ( m_client )
            m_server->SetInput( m_client->TakeInput() );

        m_server->FixedUpdate( dt );

        if ( m_client )
            m_client->ApplySnapshot( m_server->MakeSnapshot() );
    }

    void NetworkedGame::Update( float dt )
    {
        if ( m_client )
            m_client->Update( dt, g_Engine->FixedAlpha() );
    }

    void NetworkedGame::Render()
    {
        if ( m_client )
            m_client->Render();
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void NetworkedGame::StartServer( std::unique_ptr<Server> server )
    {
        m_server = std::move( server );
        m_server->Start();
    }

    void NetworkedGame::Connect( std::unique_ptr<Client> client )
    {
        assert( m_server );

        m_client = std::move( client );
        m_client->Start();

        // We may have to draw before the first tick, so grab a snapshot now
        m_server->AddPlayer();
        m_client->ApplySnapshot( m_server->MakeSnapshot() );
    }
}
