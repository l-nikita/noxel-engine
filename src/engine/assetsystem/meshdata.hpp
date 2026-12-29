#pragma once

#include <string>
#include <vector>
#include "vertex.hpp"

namespace assets
{
    struct MeshData
    {
        std::vector<Vertex> Vertices;
        std::vector<std::uint32_t> Indices;

        std::string Slot = {};
    };
}
