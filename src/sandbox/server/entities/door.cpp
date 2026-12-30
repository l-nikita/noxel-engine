#include <algorithm>

#include "server/entities/door.hpp"
#include "shared/door.hpp"
#include "game/shared/components/bodycomponent.hpp"

namespace sandbox
{
    constexpr auto DOOR_SPEED = 2.0f;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void Door::OnSpawn()
    {
        m_closedPosition = GetPosition();

        AddComponent<game::BodyComponent>( phys::BodyDesc{
            .Shape = phys::BoxShape{DOOR_HALF_EXTENTS},
            .Type = phys::BodyType::KINEMATIC,
        } );
    }

    void Door::OnFixedUpdate( float dt )
    {
        const auto step = m_open ? DOOR_SPEED * dt : -DOOR_SPEED * dt;
        m_offset = std::clamp( m_offset + step, 0.0f, 2.0f * DOOR_HALF_EXTENTS.x );

        SetPosition( m_closedPosition + Right() * m_offset );
    }
}
