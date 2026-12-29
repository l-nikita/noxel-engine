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

        MeshData LoadPrimitive( const tinygltf::Model& model, const tinygltf::Primitive& primitive );

    private:
        utils::glTF m_glTF = {};
    };
}
