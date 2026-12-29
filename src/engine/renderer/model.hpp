#pragma once

#include <memory>
#include <string>
#include <vector>

#include "assetsystem/modeldata.hpp"
#include "renderer/material.hpp"
#include "renderer/mesh.hpp"

namespace render
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class Model final
    {
    public:
        struct Part
        {
            Mesh MeshResource;
            std::string Slot;
            std::shared_ptr<Material> DefaultMaterial;
        };

    public:
        explicit Model( const assets::ModelData& data );

        const std::vector<Part>& GetParts() const;

    private:
        std::vector<Part> m_parts;
    };
}
