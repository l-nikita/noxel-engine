#include "game/client/components/c_lightcomponent.hpp"

#include "game/shared/entity.hpp"
#include "renderer/irenderpipeline.hpp"
#include "renderer/lighting.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void C_LightComponent::UpdateLight()
    {
        auto* lights = g_RenderPipeline->GetLightManager();

        // Type and shadows can't be changed on an existing light
        if ( m_light && ( !m_light->IsA( m_Type ) || m_light->IsShadowsEnabled() != m_Shadows ) )
        {
            lights->RemoveLight( m_light );
            m_light = nullptr;
        }

        if ( !m_light )
            m_light = lights->CreateLight( m_Type, m_Shadows ).Light.get();

        const auto& owner = GetOwner();
        m_light->SetEnabled( m_On && IsEnabled() && owner.IsSpawned() )
                .SetColor( m_Color )
                .SetBrightness( m_Brightness )
                .SetRadius( m_Radius )
                .SetOuterCutoff( m_OuterAngle )
                .SetInnerCutoff( m_InnerAngle )
                .SetPosition( owner.GetPosition() )
                .SetRotation( owner.GetRotation() );
    }

    void C_LightComponent::OnDestroy()
    {
        if ( m_light )
            g_RenderPipeline->GetLightManager()->RemoveLight( m_light );

        m_light = nullptr;
    }
}
