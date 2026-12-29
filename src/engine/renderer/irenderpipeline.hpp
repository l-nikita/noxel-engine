#pragma once

#include <memory>

#include "common.hpp"

namespace render::lighting
{
    class Manager;
}

namespace render
{
    //-----------------------------------------------------------------------------

    class Camera;
    class ModelRenderer;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class IRenderPipeline : public ISystem
    {
    public:
        virtual void Render() = 0;

        virtual Camera* GetCamera() const = 0;
        virtual lighting::Manager* GetLightManager() = 0;

        virtual void AddModel( std::unique_ptr<ModelRenderer> model ) = 0;
    };
}

extern render::IRenderPipeline* g_RenderPipeline;
