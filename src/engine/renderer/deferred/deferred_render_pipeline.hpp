#pragma once

#include <memory>
#include <vector>

#include "renderer/camera.hpp"
#include "renderer/irenderpipeline.hpp"
#include "renderer/material.hpp"
#include "renderer/mesh.hpp"
#include "renderer/modelrenderer.hpp"
#include "renderer/rendersystem.hpp"
#include "renderer/deferred/passes/geometrypass.hpp"
#include "renderer/deferred/passes/lightingpass.hpp"
#include "renderer/deferred/passes/skypass.hpp"
#include "renderer/deferred/passes/shadowpass.hpp"
#include "renderer/deferred/gbuffer.hpp"

namespace render::deferred
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class DeferredRenderPipeline final : public IRenderPipeline
    {
    public:
        SYSTEM_METADATA( RENDER_PIPELINE, "DeferredRenderPipeline", SysId::RENDER, SysId::ASSET_SYSTEM );

    public:
        explicit DeferredRenderPipeline( RenderSystem* render );

        SysInit Initialize() override;
        void Shutdown() override;

        void Render() override;

        Camera* GetCamera() const override;
        lighting::Manager* GetLightManager() override;

        void AddModel( std::unique_ptr<ModelRenderer> model ) override;

    private:
        void SetupSkybox();

        void ClearBackBuffer( ITextureView* bBuffer, ITextureView* bBufferDepth );
        void SetAndClearGBuffer();

        void DoGeometryPass( const std::vector<ModelRenderer*>& models );
        void DoShadowPass( IDeviceContext* context, const std::vector<ModelRenderer*>& models );
        void DoLightingPass( IDeviceContext* context, ITextureView* bBuffer );
        void DoSkyPass( IDeviceContext* context, ITextureView* bBuffer );

    private:
        std::unique_ptr<GBuffer> m_GBuffer = {};

        lighting::Manager m_lighting;

        // Passes
        std::unique_ptr<passes::GeometryPass> m_geometryPass;
        std::unique_ptr<passes::LightingPass> m_lightingPass;
        std::unique_ptr<passes::SkyPass> m_skyPass;
        std::unique_ptr<passes::ShadowPass> m_shadowPass;

        Diligent::Viewport m_viewport;

        std::unique_ptr<Camera> m_mainCamera = {};

        Diligent::RefCntAutoPtr<ITexture> m_skyboxTex;
        Diligent::RefCntAutoPtr<ITextureView> m_skyboxTexView;

        std::vector<std::unique_ptr<ModelRenderer>> m_models;

    private:
        RenderSystem* m_render = nullptr;
    };
}
