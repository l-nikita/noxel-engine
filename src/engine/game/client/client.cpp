#include "game/client/client.hpp"

#include <utility>

#include "dbg/debug.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    Client::Client()
        : m_entities( m_scene, [this]( const EntityState& state ) -> Entity& { return ReplicateEntity( state ); } )
    {
    }

    //-----------------------------------------------------------------------------
    void Client::Start()
    {
        OnStart();
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void Client::HandleInput()
    {
        m_input = OnInput();
        m_pressedButtons |= m_input.Buttons;
    }

    //-----------------------------------------------------------------------------
    void Client::Update( const float dt, const float alpha )
    {
        m_entities.Interpolate( alpha );
        m_scene.Update( dt );
        OnUpdate( dt );
    }

    //-----------------------------------------------------------------------------
    void Client::Render()
    {
        m_sceneRenderer.Render( m_scene );
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    PlayerInput Client::TakeInput()
    {
        // Don't lose buttons that were pressed and released between two ticks
        auto input = m_input;
        input.Buttons |= std::exchange( m_pressedButtons, 0 );
        return input;
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void Client::ApplySnapshot( const Snapshot& snapshot )
    {
        m_player = snapshot.Player;
        m_entities.Apply( snapshot );
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    Entity& Client::ReplicateEntity( const EntityState& state )
    {
        const auto it = m_classes.find( state.Class );
        if ( it == m_classes.end() )
            CMD_ERROR( "Entity class is not registered on the client: " + state.Class, cmd::CLIENT );

        auto& entity = it != m_classes.end() ? it->second( m_scene ) : m_scene.CreateEntity<Entity>();
        entity.SetPosition( state.Position );
        entity.SetRotation( state.Rotation );
        entity.Spawn();

        return entity;
    }
}
