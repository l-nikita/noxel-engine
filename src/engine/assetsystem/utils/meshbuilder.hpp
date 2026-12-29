#pragma once


#include "assetsystem/meshdata.hpp"
#include "common/singleton.hpp"

namespace assets::utils
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class MeshBuilder final : public Singleton<MeshBuilder>
    {
    public:
        explicit MeshBuilder();

        // Default meshes
        MeshData CreateCube( float uvScale = 1.0f );

        static void CalculateTangents( std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices );
    };
}

using MeshBuilder = assets::utils::MeshBuilder;
