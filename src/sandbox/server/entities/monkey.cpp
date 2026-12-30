#include "server/entities/monkey.hpp"

#include <cmath>

#include "game/shared/components/bodycomponent.hpp"
#include "game/shared/components/lightcomponent.hpp"
#include "game/shared/components/modelcomponent.hpp"
#include "game/shared/scene.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void Monkey::OnSpawn()
    {
        SetScale( 0.5f );
        AddComponent<game::ModelComponent>( "models/monkey_smooth.nmdl" );
        AddComponent<game::BodyComponent>( phys::BodyDesc{
            .Shape = phys::BoxShape{glm::vec3( 0.5f )},
            .Type = phys::BodyType::KINEMATIC,
        } );

        auto& spotlight = GetScene().CreateEntity<Entity>();
        spotlight.SetPosition( {0.0f, -3.0f, 11.0f} );
        m_spotlight = spotlight.GetId();

        auto& light = spotlight.AddComponent<game::LightComponent>();
        light.m_Type = render::lighting::LIGHT_SPOT;
        light.m_Shadows = true;
        light.m_Brightness = 2.0f;
        light.m_Radius = 45.0f;
        light.m_OuterAngle = 70.0f;

        spotlight.Spawn();
    }

    void Monkey::OnFixedUpdate( const float dt )
    {
        m_time += dt;

        SetPosition( {std::sin( m_time ), -3.0f, std::cos( m_time )} );
        SetRotation( glm::angleAxis( m_time * 3.0f, TRANSFORM_UP ) );

        if ( auto* spotlight = GetScene().GetEntity( m_spotlight ) )
            spotlight->LookAt( GetPosition() );
    }
}
