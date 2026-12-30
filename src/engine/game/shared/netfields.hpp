#pragma once

#include <string_view>

#include "game/shared/entity.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    // Purpose: Visit the entity and all of its components
    // Input  : fn - called as fn( object, componentName ), the name is empty for
    //               the entity itself
    // FIXME: Can't tell apart two components of the same type
    //-----------------------------------------------------------------------------
    void ForEachNetObject( Entity& entity, auto&& fn )
    {
        fn( entity, std::string_view{} );

        for ( const auto& component: entity.GetComponents() )
            fn( *component, std::string_view( component->GetType().name() ) );
    }

    //-----------------------------------------------------------------------------
    // Purpose: Visit only the fields marked with refl::NET
    //-----------------------------------------------------------------------------
    void ForEachNetField( const refl::Type& type, auto&& fn )
    {
        refl::ForEachField( type, [&]( const auto& field )
        {
            if ( refl::HasFlag( field, refl::NET ) )
                fn( field );
        } );
    }
}
