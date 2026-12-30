#pragma once

#include <glm/glm.hpp>

#include "renderer/flags.hpp"

namespace render
{
    //-----------------------------------------------------------------------------

    class Material;
    class Mesh;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    struct Renderable
    {
        const Mesh* MeshResource = nullptr;
        const Material* MaterialResource = nullptr;
        glm::mat4 Transform = glm::mat4( 1.0f );
        Flags Flags = Flags::NONE;
    };
}
