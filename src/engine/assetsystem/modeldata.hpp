#pragma once

#include <string>
#include <unordered_map>

#include "meshdata.hpp"
#include "assetsystem/asset.hpp"

namespace assets
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    struct ModelData : IAssetData
    {
        fs::Path SourcePath;
        std::vector<MeshData> Meshes;

        std::unordered_map<std::string, std::string> Materials;
    };
}
