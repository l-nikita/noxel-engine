#pragma once

#include <glm/glm.hpp>

#include "game/shared/component.hpp"
#include "renderer/lighting/lightcommon.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class LightComponent : public Component
    {
    public:
        static void Reflect( refl::Builder<LightComponent>& type )
        {
            type.Field<&LightComponent::m_On>( refl::NET | refl::SAVE );
            type.Field<&LightComponent::m_Type>( refl::NET | refl::SAVE );
            type.Field<&LightComponent::m_Shadows>( refl::NET | refl::SAVE );
            type.Field<&LightComponent::m_Color>( refl::NET | refl::SAVE );
            type.Field<&LightComponent::m_Brightness>( refl::NET | refl::SAVE );
            type.Field<&LightComponent::m_Radius>( refl::NET | refl::SAVE );
            type.Field<&LightComponent::m_OuterAngle>( refl::NET | refl::SAVE );
            type.Field<&LightComponent::m_InnerAngle>( refl::NET | refl::SAVE );
        }

        bool m_On = true;
        render::lighting::LightType m_Type = render::lighting::LIGHT_POINT;
        bool m_Shadows = false;

        glm::vec3 m_Color = glm::vec3( 1.0f );
        float m_Brightness = 1.0f;
        float m_Radius = 15.0f;

        // Spot lights only, degrees
        float m_OuterAngle = 75.0f;
        float m_InnerAngle = 65.0f;
    };
}
