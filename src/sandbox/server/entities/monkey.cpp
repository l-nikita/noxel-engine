#include "server/entities/monkey.hpp"

#include <cmath>

#include "game/shared/components/bodycomponent.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void Monkey::OnSpawn()
    {
        AddComponent<game::BodyComponent>( phys::BodyDesc{
            .Shape = phys::BoxShape{glm::vec3( 0.5f )},
            .Type = phys::BodyType::KINEMATIC,
        } );
    }

    void Monkey::OnFixedUpdate( const float dt )
    {
        m_time += dt;

        SetPosition( {std::sin( m_time ), -3.0f, std::cos( m_time )} );
        SetRotation( glm::angleAxis( m_time * 3.0f, TRANSFORM_UP ) );
    }
}
