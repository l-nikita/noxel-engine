#include "game/server/server.hpp"

#include "game/shared/netfields.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void Server::Start()
    {
        OnStart();
    }

    void Server::AddPlayer()
    {
        m_player = OnPlayerJoin().GetId();
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void Server::SetInput( const PlayerInput& input )
    {
        auto player = m_scene.GetEntity( m_player );
        if ( !player )
            return;

        // Never trust the client, a longer vector is a speed hack
        auto checked = input;
        if ( const auto length = glm::length( input.Move ); length > 1.0f )
            checked.Move /= length;

        OnPlayerInput( *player, checked );
    }

    void Server::FixedUpdate( const float dt )
    {
        m_scene.FixedUpdate( dt );
        ++m_tick;
    }

    //-----------------------------------------------------------------------------
    Snapshot Server::MakeSnapshot() const
    {
        Snapshot snapshot{.Tick = m_tick, .Player = m_player};

        for ( const auto& entity: m_scene.GetEntities() )
        {
            if ( !entity->IsSpawned() || entity->IsDestroyed() || !refl::HasFlag( entity->GetType(), refl::NET ) )
                continue;

            auto& state = snapshot.Entities.emplace_back( EntityState{
                .Id = entity->GetId(),
                .Class = entity->GetType().name(),
                .Position = entity->GetPosition(),
                .Rotation = entity->GetRotation(),
            } );

            ForEachNetObject( *entity, [&]( auto& object, const std::string_view component )
            {
                const auto& type = object.GetType();
                const auto instance = type.from_void( dynamic_cast<const void*>(&object) );

                ForEachNetField( type, [&]( const auto& field )
                {
                    state.Fields.push_back( {std::string( component ), field.name(), field.get( instance )} );
                } );
            } );
        }

        return snapshot;
    }
}
