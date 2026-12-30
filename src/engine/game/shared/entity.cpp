#include "game/shared/entity.hpp"

#include <algorithm>
#include <cassert>
#include <iterator>

#include "game/shared/scene.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void Entity::RegisterComponent( Component& component )
    {
        assert( m_scene && "Entity has no scene yet, do not add components in its constructor" );
        m_scene->m_components[ typeid( component ) ].push_back( &component );
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void Entity::RemoveComponent( Component& component )
    {
        assert( &component.GetOwner() == this );

        component.m_removed = true;
        m_hasRemovedComponents = true;
    }

    //-----------------------------------------------------------------------------
    void Entity::DeleteRemovedComponents()
    {
        if ( !m_hasRemovedComponents )
            return;

        m_hasRemovedComponents = false;

        const auto dead = std::ranges::stable_partition( m_components, []( const auto& comp )
        {
            return !comp->IsRemoved();
        } );

        // OnDestroy can add or remove other components, so take these out first
        const std::vector removed( std::make_move_iterator( dead.begin() ),
                                   std::make_move_iterator( dead.end() ) );
        m_components.erase( dead.begin(), dead.end() );

        for ( const auto& comp: removed )
        {
            comp->OnDestroy();
            m_scene->UnregisterComponent( *comp );
        }
    }
}
