#include "game/shared/entity.hpp"

#include <cassert>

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
}
