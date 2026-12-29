#pragma once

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
    };
}
