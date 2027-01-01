#include "game/client/client.hpp"

#include <string_view>
#include <utility>

#include "dbg/debug.hpp"
#include "game/client/components/c_lightcomponent.hpp"
#include "game/client/components/c_modelcomponent.hpp"
#include "game/shared/components/skycomponent.hpp"
#include "game/shared/netfields.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    Client::Client()
        : m_entities( m_scene, [this]( const EntityState& state ) -> Entity& { return ReplicateEntity( state ); },
                      [this]( Entity& entity, const EntityState& state ) { ReplicateComponents( entity, state ); } )
    {
        RegisterComponent<ModelComponent, C_ModelComponent>();
        RegisterComponent<LightComponent, C_LightComponent>();
        RegisterComponent<SkyComponent>();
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
        // No client class means that components are enough
        const auto it = m_classes.find( state.Class );
        auto& entity = it != m_classes.end() ? it->second( m_scene ) : m_scene.CreateEntity<Entity>();
        entity.SetPosition( state.Position );
        entity.SetRotation( state.Rotation );
        entity.SetScale( state.Scale );
        ReplicateComponents( entity, state );
        entity.Spawn();

        return entity;
    }

    //-----------------------------------------------------------------------------
    // Purpose: Add components that the server has and we don't
    //-----------------------------------------------------------------------------
    void Client::ReplicateComponents( Entity& entity, const EntityState& state )
    {
        std::string_view last; // fields of one component go in a row

        for ( const auto& field: state.Fields )
        {
            if ( field.Component == last )
                continue;

            last = field.Component;
            if ( HasNetComponent( entity, last ) )
                continue;

            if ( const auto it = m_componentClasses.find( field.Component ); it != m_componentClasses.end() )
                it->second( entity );
            else
                CMD_ERROR( "Component is not registered on the client: " + field.Component, cmd::CLIENT );
        }
    }
}
