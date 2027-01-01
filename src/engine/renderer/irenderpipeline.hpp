#pragma once

#include <span>

#include "common.hpp"
#include "renderer/rendersystem.hpp"

namespace render::lighting
{
    class Manager;
}

namespace render
{
    //-----------------------------------------------------------------------------

    class Camera;
    struct Renderable;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class IRenderPipeline : public ISystem
    {
    public:
        virtual void Render( std::span<const Renderable> renderables ) = 0;

        virtual Camera* GetCamera() const = 0;
        virtual lighting::Manager* GetLightManager() = 0;

        virtual void SetSky( const std::string& skyPath ) = 0;
    };
}

extern render::IRenderPipeline* g_RenderPipeline;
