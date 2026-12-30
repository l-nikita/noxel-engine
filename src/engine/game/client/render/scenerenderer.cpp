#include "game/client/render/scenerenderer.hpp"
#include "game/client/components/c_lightcomponent.hpp"
#include "game/client/components/c_modelcomponent.hpp"
#include "game/shared/scene.hpp"
#include "renderer/irenderpipeline.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void SceneRenderer::Render( const Scene& scene )
    {
        for ( auto* light: scene.GetComponents<C_LightComponent>() )
            light->UpdateLight();

        g_RenderPipeline->Render( BuildRenderablesList( scene ) );
    }

    //-----------------------------------------------------------------------------
    const std::vector<render::Renderable>& SceneRenderer::BuildRenderablesList( const Scene& scene )
    {
        m_items.clear();

        for ( const auto* model: scene.GetComponents<C_ModelComponent>() )
        {
            const auto& entity = model->GetOwner();
            if ( !entity.IsSpawned() || !model->IsEnabled() || !model->m_Visible || !model->GetModel() )
                continue;

            const auto transform = entity.GetTransformMatrix();
            const auto& parts = model->GetModel()->GetParts();

            for ( std::size_t i = 0; i < parts.size(); ++i )
            {
                m_items.push_back( render::Renderable{
                    .MeshResource = &parts[ i ].MeshResource,
                    .MaterialResource = &model->GetMaterial( i ),
                    .Transform = transform,
                    .Flags = model->m_Flags,
                } );
            }
        }

        return m_items;
    }
}
