#include "game/client/replicatedentities.hpp"

#include <algorithm>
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

        ForEachNetObject( entity, [&]( auto& object )
        {
            ForEachNetField( object, [&]( const std::string_view component, const auto& field )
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

                // Components that only exist on the client are fine
                if ( component.empty() || std::ranges::contains( state.Fields, component, &FieldState::Component ) )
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
        ForEachNetObject( entity, [&]( auto& object )
        {
            bool changed = false;

            ForEachNetField( object, [&]( const std::string_view component, const auto& field )
            {
                for ( std::size_t i = 0; i < current.size(); ++i )
                {
                    const auto& sent = current[ i ];
                    if ( sent.Component != component || sent.Name != field.name() )
                        continue;

                    // Fields move when components are added or removed
                    const bool same = ( i < previous.size() && previous[ i ] == sent )
                                      || std::ranges::contains( previous, sent );
                    if ( !same )
                        changed |= refl::SetField( object.GetType(), dynamic_cast<void*>(&object), sent.Name, sent.Value );

                    return;
                }
            } );

            if ( changed )
                object.OnDataChanged();
        } );
    }

    //-----------------------------------------------------------------------------
    // Purpose: Remove components that the server had in the previous snapshot, but
    //          not anymore. Components of the client itself are not touched.
    //-----------------------------------------------------------------------------
    static void RemoveComponents( Entity& entity, const std::vector<FieldState>& previous,
                                  const std::vector<FieldState>& current )
    {
        for ( const auto& component: entity.GetComponents() )
        {
            bool removed = false;

            ForEachNetField( *component, [&]( const std::string_view name, const auto& )
            {
                removed |= std::ranges::contains( previous, name, &FieldState::Component )
                        && !std::ranges::contains( current, name, &FieldState::Component );
            } );

            if ( removed )
                entity.RemoveComponent( *component );
        }
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    ReplicatedEntities::ReplicatedEntities( Scene& scene, CreateFn create, AddComponentsFn addComponents )
        : m_scene( scene ), m_create( std::move( create ) ), m_addComponents( std::move( addComponents ) )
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
            {
                const auto& previous = replica.Current.Fields;
                if ( !isNew && !std::ranges::equal( previous, state.Fields, {}, &FieldState::Component,
                                                    &FieldState::Component ) )
                {
                    RemoveComponents( *entity, previous, state.Fields );
                    m_addComponents( *entity, state );
                    CheckFields( *entity, state );
                }

                ApplyFields( *entity, previous, state.Fields );
            }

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
                entity->SetScale( glm::mix( replica.Previous.Scale, replica.Current.Scale, alpha ) );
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
