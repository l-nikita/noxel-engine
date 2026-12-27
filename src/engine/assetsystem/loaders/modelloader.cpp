#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_INCLUDE_STB_IMAGE
#define TINYGLTF_NO_INCLUDE_STB_IMAGE_WRITE

#include <nlohmann/json.hpp>
#include <stb_image.h>
#include <stb_image_write.h>
#include <tiny_gltf.h>

#include "assetsystem/loaders/modelloader.hpp"
#include "assetsystem/iassetsystem.hpp"

namespace assets::loaders
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    ModelDataLoad ModelLoader::LoadImpl( fs::IFileSystem* fileSystem, const Asset* asset )
    {
        //-----------------------------------------------------------------------------
        // Parse asset
        auto parseResult = fileSystem->ReadText( asset->Path );
        if ( !parseResult )
        {
            return std::unexpected(
                AssetError{AssetErrorCode::READ_FAILED, parseResult.error(), asset->Path}
            );
        }

        auto json = nlohmann::json::parse( parseResult.value() );

        //-----------------------------------------------------------------------------
        // Load data
        auto data = std::make_unique<ModelData>();

        // 1. Find model
        data->SourcePath = json.value( "source", "" );

        auto findMeshResult = g_Assets->FindAsset( data->SourcePath, Type::MESH );
        if ( !findMeshResult )
        {
            return std::unexpected(
                AssetError{AssetErrorCode::DEPENDENCY_NOT_FOUND, "Mesh asset is invalid", {}}
            );
        }

        auto srcPath = g_Assets->GetAsset( findMeshResult.value() )->Path;

        // 2. Read model
        auto readResult = fileSystem->Read( srcPath );
        if ( !readResult )
        {
            return std::unexpected(
                AssetError{AssetErrorCode::READ_FAILED, readResult.error(), asset->Path}
            );
        }

        // 3. Load glTF model
        auto buffer = readResult.value();

        const auto baseDir = fileSystem->Absolute( srcPath ).parent_path().string();
        const auto size = static_cast<unsigned int>(buffer.size());
        const bool isBinary = std::string_view( reinterpret_cast<const char*>(buffer.data()), size )
                .starts_with( "glTF" );

        tinygltf::Model model;
        tinygltf::TinyGLTF loader;

        std::string err, warn;

        const bool loaded = isBinary
                                ? loader.LoadBinaryFromMemory( &model, &err, &warn, buffer.data(), size, baseDir )
                                : loader.LoadASCIIFromString( &model, &err, &warn,
                                                              reinterpret_cast<const char*>(buffer.data()),
                                                              size, baseDir );
        if ( !loaded )
        {
            return std::unexpected(
                AssetError{
                    AssetErrorCode::INVALID_DATA,
                    std::format( "Failed to load glTF file: {}\n{}", srcPath.string(), err ),
                    asset->Path
                }
            );
        }

        if ( !warn.empty() )
            CMD_WARNING( "glTF Warning: " + asset->Path.string() + " - " + warn, cmd::ASSETSYSTEM );

        if ( !err.empty() )
            CMD_ERROR( "glTF Error: " + asset->Path.string() + " - " + err, cmd::ASSETSYSTEM );

        if ( model.meshes.empty() )
        {
            return std::unexpected(
                AssetError{
                    AssetErrorCode::INVALID_DATA,
                    std::format( "glTF file has no meshes: {}", srcPath.string() ),
                    asset->Path
                }
            );
        }

        const auto& mesh = model.meshes.front();
        CMD_DMSG( std::to_string( mesh.primitives.size() ) );

        return data.release();
    }
}
