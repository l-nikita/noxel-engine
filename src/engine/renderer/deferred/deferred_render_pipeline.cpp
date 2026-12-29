#include <glm/matrix.hpp>

#include "renderer/deferred/deferred_render_pipeline.hpp"
#include "assetsystem/iassetsystem.hpp"
#include "dbg/debug.hpp"
#include "engine/window.hpp"
#include "renderer/camera.hpp"
#include "renderer/factory.hpp"
#include "renderer/rendersystem.hpp"

namespace render::deferred
{
    //-----------------------------------------------------------------------------

    using namespace Diligent;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    DeferredRenderPipeline::DeferredRenderPipeline( RenderSystem* render )
        : m_lighting( render ), m_render( render )
    {
        passes::DeferredPassContext ctx{
            .Render = render,
            .Pipeline = this,
        };

        m_geometryPass = std::make_unique<passes::GeometryPass>( ctx );
        m_lightingPass = std::make_unique<passes::LightingPass>( ctx );
        m_skyPass = std::make_unique<passes::SkyPass>( ctx );
        m_shadowPass = std::make_unique<passes::ShadowPass>( ctx );
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    SysInit DeferredRenderPipeline::Initialize()
    {
        auto window = m_render->GetWindow();
        auto [ wW, wH ] = window->GetSize();

        m_mainCamera = std::make_unique<Camera>( wW, wH );
        m_mainCamera->SetFOV( 95.0f )
                .SetNear( 0.01f )
                .SetFar( 100.0f );

        m_GBuffer = std::make_unique<GBuffer>( m_render, this );
        m_GBuffer->Setup( wW, wH );

        m_geometryPass->Setup();
        m_lightingPass->Setup();
        m_skyPass->Setup();
        m_shadowPass->Setup();

        m_viewport.Width = static_cast<float>(wW);
        m_viewport.Height = static_cast<float>(wH);

        SetupSkybox();

        window->SubscribeResize( [this]( const WindowSize& size )
        {
            auto [ newWW, newWH ] = size;

            m_GBuffer->Setup( newWW, newWH );
            m_mainCamera->Resize( newWW, newWH );

            m_viewport.Width = static_cast<float>(newWW);
            m_viewport.Height = static_cast<float>(newWH);
        } );

        return {};
    }

    void DeferredRenderPipeline::Shutdown()
    {
        m_models.clear();

        m_GBuffer.reset();
        m_mainCamera.reset();
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void DeferredRenderPipeline::Render()
    {
        auto swapChain = m_render->GetSwapChain();
        auto context = m_render->GetContext();

        std::vector<ModelRenderer*> models;
        for ( const auto& model: m_models )
        {
            if ( model && !HasFlag( model->m_Flags, flags::NO_DRAW ) )
                models.push_back( model.get() );
        }

        std::vector<ModelRenderer*> shadowsModels;
        for ( const auto& model: m_models )
        {
            if ( model && !HasFlag( model->m_Flags, flags::NO_SHADOWS ) )
                shadowsModels.push_back( model.get() );
        }

        ITextureView* bBuffer = swapChain->GetCurrentBackBufferRTV();
        ITextureView* bBufferDepth = swapChain->GetDepthBufferDSV();

        ClearBackBuffer( bBuffer, bBufferDepth );

        //----------------------------------------------
        SetAndClearGBuffer();

        context->SetViewports( 1, &m_viewport, 0, 0 );

        DoGeometryPass( models );
        DoShadowPass( context, shadowsModels );
        DoLightingPass( context, bBuffer );
        DoSkyPass( context, bBuffer );

        /*
        auto swapChain = g_Render->GetSwapChain();
        auto context = g_Render->GetContext();

        ITextureView* bBuffer = swapChain->GetCurrentBackBufferRTV();

        CopyTextureAttribs copyAttribs;
        copyAttribs.pSrcTexture = m_GBuffer->GetPosition().Texture;
        copyAttribs.SrcTextureTransitionMode = RESOURCE_STATE_TRANSITION_MODE_TRANSITION;
        copyAttribs.pDstTexture = bBuffer->GetTexture();
        copyAttribs.DstTextureTransitionMode = RESOURCE_STATE_TRANSITION_MODE_TRANSITION;

        context->CopyTexture( copyAttribs );
        */

        //----------------------------------------------
        m_render->Present();
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    Camera* DeferredRenderPipeline::GetCamera() const
    {
        return m_mainCamera.get();
    }

    lighting::Manager* DeferredRenderPipeline::GetLightManager()
    {
        return &m_lighting;
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void DeferredRenderPipeline::SetupSkybox()
    {
        auto factory = m_render->GetFactory();

        auto skyboxMat = g_Assets->FindAsset( "materials/skybox.nmt", assets::Type::MATERIAL );
        if ( !skyboxMat )
            FATAL_ERROR( "Skybox material not found", cmd::RENDERING );

        m_skyboxTex = m_render->GetDefaultTextures().BlackCube;
        //m_skyboxTex = factory->CreateTextureCube( skyboxMat.value() );
        m_skyboxTexView = m_skyboxTex->GetDefaultView( TEXTURE_VIEW_SHADER_RESOURCE );
    }

    //-----------------------------------------------------------------------------
    void DeferredRenderPipeline::AddModel( std::unique_ptr<ModelRenderer> model )
    {
        if ( model )
            m_models.push_back( std::move( model ) );
    }

    //-----------------------------------------------------------------------------
    void DeferredRenderPipeline::ClearBackBuffer( ITextureView* bBuffer, ITextureView* bBufferDepth )
    {
        auto context = m_render->GetContext();

        context->SetRenderTargets( 1, &bBuffer, bBufferDepth, RESOURCE_STATE_TRANSITION_MODE_TRANSITION );

        context->ClearRenderTarget( bBuffer, CLEAR_COLOR, RESOURCE_STATE_TRANSITION_MODE_TRANSITION );
        context->ClearDepthStencil( bBufferDepth, CLEAR_DEPTH_FLAG, 0.0f, 0,
                                    RESOURCE_STATE_TRANSITION_MODE_TRANSITION );
    }

    //-----------------------------------------------------------------------------
    void DeferredRenderPipeline::SetAndClearGBuffer()
    {
        auto context = m_render->GetContext();

        ITextureView* rtvs[ ] = {
            m_GBuffer->GetColor().RTV,
            m_GBuffer->GetNormal().RTV,
            m_GBuffer->GetPosition().RTV,
            m_GBuffer->GetSpecular().RTV
        };

        auto gBufferDSV = m_GBuffer->GetDSV();
        context->SetRenderTargets( std::size( rtvs ), rtvs, gBufferDSV, RESOURCE_STATE_TRANSITION_MODE_TRANSITION );

        for ( auto rtv: rtvs )
            context->ClearRenderTarget( rtv, CLEAR_COLOR, RESOURCE_STATE_TRANSITION_MODE_TRANSITION );

        context->ClearDepthStencil( gBufferDSV, CLEAR_DEPTH_FLAG, 0.0f, 0, RESOURCE_STATE_TRANSITION_MODE_TRANSITION );
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void DeferredRenderPipeline::DoGeometryPass( const std::vector<ModelRenderer*>& models )
    {
        passes::GeometryPassContext ctx{
            .GBuffer = m_GBuffer.get(),
            .Camera = m_mainCamera.get(),
            .ModelRenderers = models,
        };
        m_geometryPass->Render( ctx );
    }

    //-----------------------------------------------------------------------------
    void DeferredRenderPipeline::DoShadowPass( IDeviceContext* context,
                                               const std::vector<ModelRenderer*>& models )
    {
        const auto& lights = m_lighting.GetLights();
        for ( auto& [ light, shadowMap ]: lights )
        {
            if ( !light )
                continue;

            if ( !light->IsEnabled() || !light->IsShadowsEnabled() )
                continue;

            Viewport viewport;
            viewport.Width = static_cast<float>(shadowMap->GetSize());
            viewport.Height = static_cast<float>(shadowMap->GetSize());
            viewport.MinDepth = 0.0f;
            viewport.MaxDepth = 1.0f;

            context->SetViewports( 1, &viewport, 0, 0 );

            context->SetRenderTargets(
                0,
                nullptr,
                shadowMap->GetDSV(),
                RESOURCE_STATE_TRANSITION_MODE_TRANSITION );

            context->ClearDepthStencil(
                shadowMap->GetDSV(),
                CLEAR_DEPTH_FLAG,
                1.0f,
                0,
                RESOURCE_STATE_TRANSITION_MODE_TRANSITION );

            passes::ShadowPassContext shpc{
                .Light = light.get(),
                .ModelRenderers = models
            };

            m_shadowPass->Render( shpc );
        }

        context->SetViewports( 1, &m_viewport, 0, 0 );
    }

    //-----------------------------------------------------------------------------
    void DeferredRenderPipeline::DoLightingPass( IDeviceContext* context, ITextureView* bBuffer )
    {
        context->SetRenderTargets(
            1,
            &bBuffer,
            nullptr,
            RESOURCE_STATE_TRANSITION_MODE_TRANSITION
        );

        passes::LightingPassContext lpc{
            .GBuffer = m_GBuffer.get(),
            .Camera = m_mainCamera.get(),
            .SkyTextureView = m_skyboxTexView.RawPtr()
        };
        m_lightingPass->Render( lpc );
    }

    //-----------------------------------------------------------------------------
    void DeferredRenderPipeline::DoSkyPass( IDeviceContext* context, ITextureView* bBuffer )
    {
        context->SetRenderTargets(
            1,
            &bBuffer,
            m_GBuffer->GetDSV(),
            RESOURCE_STATE_TRANSITION_MODE_TRANSITION );

        passes::SkyPassContext spc{
            .Camera = m_mainCamera.get(),
            .SkyTextureView = m_skyboxTexView.RawPtr()
        };

        m_skyPass->Render( spc );
    }
}
