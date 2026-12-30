#include <algorithm>

#include "server/entities/door.hpp"
#include "game/shared/scene.hpp"
#include "game/shared/components/bodycomponent.hpp"
#include "game/shared/components/modelcomponent.hpp"

namespace sandbox
{
    constexpr auto DOOR_SPEED = 2.0f;
    constexpr auto DOOR_HALF_EXTENTS = glm::vec3( 0.61f, 1.37f, 0.0127f );

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void Door::OnSpawn()
    {
        m_startPos = GetPosition();

        AddComponent<game::BodyComponent>( phys::BodyDesc{
            .Shape = phys::BoxShape{DOOR_HALF_EXTENTS},
            .Type = phys::BodyType::KINEMATIC,
        } );

        AddComponent<game::ModelComponent>( "models/doors/wood_door_01/wood_door_01.nmdl" );

        auto& frame = GetScene().CreateEntity<Entity>();
        frame.AddComponent<game::ModelComponent>( "models/doors/wood_door_01/wood_door_01_frame.nmdl" );
        frame.SetPosition( GetPosition() );
        frame.Spawn();
    }

    void Door::OnFixedUpdate( float dt )
    {
        const auto step = m_open ? DOOR_SPEED * dt : -DOOR_SPEED * dt;
        m_offset = std::clamp( m_offset + step, 0.0f, 2.0f * DOOR_HALF_EXTENTS.x );

        SetPosition( m_startPos + Right() * m_offset );
    }
}
