#pragma once

#include <string>
#include <vector>

#include "renderer/renderable.hpp"

namespace game
{
    //-----------------------------------------------------------------------------

    class Scene;

    //-----------------------------------------------------------------------------
    // Decides what to draw, the render pipeline decides how
    //-----------------------------------------------------------------------------
    class SceneRenderer final
    {
    public:
        void Render( const Scene& scene );

        // Valid until the next call
        const std::vector<render::Renderable>& BuildRenderablesList( const Scene& scene );

        // Empty if the scene has no sky
        static std::string GetSky( const Scene& scene );

    private:
        std::vector<render::Renderable> m_items;
    };
}
