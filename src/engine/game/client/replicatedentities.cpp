#include "game/client/replicatedentities.hpp"

#include <bit>
#include <ranges>
#include <utility>

#include "dbg/debug.hpp"
#include "game/shared/netfields.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    static std::uint64_t ToKey( const EntityId id )
    {
        return std::bit_cast<std::uint64_t>( id );
    }

    //-----------------------------------------------------------------------------
    // Purpose: Complain if the server and client versions of a class don't have the
    //          same NET fields. Nothing else will catch this mistake.
    //-----------------------------------------------------------------------------
    static void CheckFields( Entity& entity, const EntityState& state )
    {
        const auto report = [&]( const std::string_view component, const std::string_view field, const char* problem )
        {
            auto name = state.Class + ".";
            if ( !component.empty() )
                name.append( component ).append( "." );

            CMD_ERROR( name.append( field ).append( problem ), cmd::CLIENT );
        };

        std::vector<bool> known( state.Fields.size() );

        ForEachNetObject( entity, [&]( auto& object, const std::string_view component )
        {
            ForEachNetField( object.GetType(), [&]( const auto& field )
            {
                for ( std::size_t i = 0; i < known.size(); ++i )
                {
                    const auto& sent = state.Fields[ i ];
                    if ( sent.Component != component || sent.Name != field.name() )
                        continue;

                    known[ i ] = true;
                    if ( sent.Value.type() != field.type() )
                        report( component, field.name(), " has different types on the server and the client" );

                    return;
                }

                report( component, field.name(), " is not sent by the server" );
            } );
        } );

        for ( std::size_t i = 0; i < known.size(); ++i )
        {
            if ( !known[ i ] )
                report( state.Fields[ i ].Component, state.Fields[ i ].Name, " does not exist on the client" );
        }
    }

    //-----------------------------------------------------------------------------
    // Purpose: Copy changed fields and call OnDataChanged on whoever owns them
    //-----------------------------------------------------------------------------
    static void ApplyFields( Entity& entity, const std::vector<FieldState>& previous,
                             const std::vector<FieldState>& current )
    {
        ForEachNetObject( entity, [&]( auto& object, const std::string_view component )
        {
            bool changed = false;

            for ( std::size_t i = 0; i < current.size(); ++i )
            {
                const auto& field = current[ i ];
                if ( field.Component != component || ( i < previous.size() && previous[ i ] == field ) )
                    continue;

                changed |= refl::SetField( object.GetType(), dynamic_cast<void*>( &object ), field.Name, field.Value );
            }

            if ( changed )
                object.OnDataChanged();
        } );
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    ReplicatedEntities::ReplicatedEntities( Scene& scene, CreateFn create )
        : m_scene( scene ), m_create( std::move( create ) )
    {
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void ReplicatedEntities::Apply( const Snapshot& snapshot )
    {
        for ( const auto& state: snapshot.Entities )
        {
            const auto [ it, isNew ] = m_replicas.try_emplace( ToKey( state.Id ) );
            auto& replica = it->second;

            if ( isNew )
            {
                auto& entity = m_create( state );
                replica.Local = entity.GetId();
                CheckFields( entity, state );
            }

            if ( auto* entity = m_scene.GetEntity( replica.Local ) )
                ApplyFields( *entity, replica.Current.Fields, state.Fields );

            replica.Previous = isNew ? state : replica.Current;
            replica.Current = state;
            replica.Tick = snapshot.Tick;
        }

        // Remove entities the server didn't mention
        std::erase_if( m_replicas, [&]( const auto& item )
        {
            const auto& replica = item.second;
            if ( replica.Tick == snapshot.Tick )
                return false;

            if ( auto* entity = m_scene.GetEntity( replica.Local ) )
                entity->Destroy();

            return true;
        } );
    }

    //-----------------------------------------------------------------------------
    void ReplicatedEntities::Interpolate( const float alpha )
    {
        // TODO: Assumes a snapshot every tick. Need a history of them once we have real networking
        for ( const auto& replica: m_replicas | std::views::values )
        {
            if ( auto* entity = m_scene.GetEntity( replica.Local ) )
            {
                entity->SetPosition( glm::mix( replica.Previous.Position, replica.Current.Position, alpha ) );
                entity->SetRotation( glm::slerp( replica.Previous.Rotation, replica.Current.Rotation, alpha ) );
            }
        }
    }

    //-----------------------------------------------------------------------------
    Entity* ReplicatedEntities::Find( const EntityId serverId ) const
    {
        const auto it = m_replicas.find( ToKey( serverId ) );
        return it != m_replicas.end() ? m_scene.GetEntity( it->second.Local ) : nullptr;
    }
}
