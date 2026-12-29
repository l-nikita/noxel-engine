#pragma once

#include "assetsystem/asset.hpp"
#include "assetsystem/iassetloader.hpp"
#include "assetsystem/modeldata.hpp"
#include "assetsystem/utils/gltf.hpp"
#include "dbg/debug.hpp"

namespace assets::loaders
{
    //-----------------------------------------------------------------------------

    using ModelDataLoad = std::expected<ModelData*, AssetError>;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class ModelLoader : public IAssetLoader<ModelData>
    {
    public:
        ~ModelLoader() override = default;

        ModelDataLoad LoadImpl( fs::IFileSystem* fileSystem, const Asset* asset ) override;

    private:
        ModelDataLoad LoadGlTF( const fs::IFileSystem* fileSystem,
                                const fs::ByteBuffer& buffer,
                                const fs::Path& srcPath,
                                const Asset* asset,
                                std::unique_ptr<ModelData> data );

        ModelDataLoad LoadObj( const fs::IFileSystem* fileSystem,
                               const fs::ByteBuffer& buffer,
                               const fs::Path& srcPath,
                               const Asset* asset,
                               std::unique_ptr<ModelData> data );

    private:
        utils::glTF m_glTF = {};
    };
}
