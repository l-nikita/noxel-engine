#pragma once

#include <algorithm>
#include <concepts>
#include <string_view>

#include "game/shared/entity.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    // Purpose: Visit the entity and all of its components
    //-----------------------------------------------------------------------------
    void ForEachNetObject( Entity& entity, auto&& fn )
    {
        fn( entity );

        for ( const auto& component: entity.GetComponents() )
        {
            if ( !component->IsRemoved() )
                fn( *component );
        }
    }

    //-----------------------------------------------------------------------------
    // Purpose: Visit only the fields marked with refl::NET
    // Input  : fn - called as fn( component, field ). The name is empty for entities.
    //               For components it's the class that declares the field, that's how
    //               ModelComponent finds C_ModelComponent on the client
    // FIXME: Can't tell apart two components of the same type
    //-----------------------------------------------------------------------------
    template<typename Object>
    void ForEachNetField( const Object& object, auto&& fn )
    {
        refl::ForEachField( object.GetType(), [&]( const auto& field, const refl::Type& owner )
        {
            if ( refl::HasFlag( field, refl::NET ) )
                fn( std::derived_from<Object, Entity> ? std::string_view{} : std::string_view( owner.name() ), field );
        } );
    }

    //-----------------------------------------------------------------------------
    // Purpose: Does the client need to know about this entity? Plain entities are
    //          sent too if they have something to show, e.g. ModelComponent
    //-----------------------------------------------------------------------------
    inline bool IsNetworked( const Entity& entity )
    {
        return refl::HasFlag( entity.GetType(), refl::NET )
               || std::ranges::any_of( entity.GetComponents(), []( const auto& component )
               {
                   return !component->IsRemoved() && refl::HasFlag( component->GetType(), refl::NET );
               } );
    }

    //-----------------------------------------------------------------------------
    // Purpose: Find a component by the name used in ForEachNetField
    //-----------------------------------------------------------------------------
    inline bool HasNetComponent( const Entity& entity, const std::string_view name )
    {
        bool found = false;

        for ( const auto& component: entity.GetComponents() )
        {
            if ( !component->IsRemoved() )
                ForEachNetField( *component, [&]( const std::string_view owner, const auto& ) { found |= owner == name; } );
        }

        return found;
    }
}
