#include "server/entities/lamp.hpp"

#include <array>

#include "game/shared/components/lightcomponent.hpp"
#include "game/shared/components/modelcomponent.hpp"
#include "shared/level.hpp"

namespace sandbox
{
    constexpr auto LAMP_STEP_TIME = 2.0f;
    constexpr std::array LAMP_COLORS = {
        glm::vec3( 1.0f, 0.1f, 0.1f ),
        glm::vec3( 0.1f, 1.0f, 0.1f ),
        glm::vec3( 0.2f, 0.4f, 1.0f ),
    };

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void Lamp::OnSpawn()
    {
        SetScale( 0.3f );

        m_light = &AddComponent<game::LightComponent>();
        m_light->m_Radius = 6.0f;
        m_light->m_Brightness = 3.0f;

        m_model = &AddComponent<game::ModelComponent>( "models/monkey_smooth.nmdl" );
    }

    void Lamp::OnFixedUpdate( const float dt )
    {
        m_time += dt;

        // Every color, then off
        const auto step = static_cast<std::size_t>( m_time / LAMP_STEP_TIME ) % ( LAMP_COLORS.size() + 1 );

        m_light->m_On = step < LAMP_COLORS.size();
        if ( m_light->m_On )
            m_light->m_Color = LAMP_COLORS[ step ];

        m_model->m_Material = m_light->m_On ? LEVEL_TILE : LEVEL_METAL;
    }
}
