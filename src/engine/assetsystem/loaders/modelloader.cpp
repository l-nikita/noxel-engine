#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_INCLUDE_STB_IMAGE
#define TINYGLTF_NO_INCLUDE_STB_IMAGE_WRITE

#include <nlohmann/json.hpp>
#include <stb_image.h>
#include <stb_image_write.h>
#include <tiny_gltf.h>

#include "assetsystem/loaders/modelloader.hpp"

namespace assets::loaders
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    ModelDataLoad ModelLoader::Load( fs::IFileSystem* fileSystem, const Asset* asset )
    {
        if ( !fileSystem ) return std::unexpected( "Filesystem is invalid" );
        if ( !asset ) return std::unexpected( "Asset is invalid" );

        auto jsonStr = fileSystem->ReadText( asset->Path );
        if ( jsonStr.empty() )
            return std::unexpected( "Model meta is invalid: " + asset->Path.string() );

        try
        {
            nlohmann::json json = nlohmann::json::parse( jsonStr );
            auto data = std::make_unique<ModelData>();
            data->MeshPath = json.value( "mesh_path", "" );
            if ( data->MeshPath.empty() )
                return std::unexpected( "Model has no mesh_path: " + asset->Path.string() );

            auto meshPath = asset->Path.parent_path() / data->MeshPath;
            if ( !g_FileSystem->Exists( meshPath ) )
            {
                meshPath = data->MeshPath;
                if ( !g_FileSystem->Exists( meshPath ) )
                    return std::unexpected( "Couldn't find mesh file: " + meshPath.string() );
            }

            tinygltf::Model model;
            tinygltf::TinyGLTF loader;

            std::string err;
            std::string warn;

            auto buffer = fileSystem->Read( meshPath );
            if ( buffer.empty() )
                return std::unexpected( "Failed to read file buffer from path: " + meshPath.string() );

            const auto baseDir = fileSystem->Absolute( meshPath ).parent_path().string();
            const auto size = static_cast<unsigned int>(buffer.size());
            const bool isBinary = std::string_view( reinterpret_cast<const char*>(buffer.data()), size )
                    .starts_with( "glTF" );

            const bool loaded = isBinary
                                    ? loader.LoadBinaryFromMemory( &model, &err, &warn, buffer.data(), size, baseDir )
                                    : loader.LoadASCIIFromString( &model, &err, &warn,
                                                                  reinterpret_cast<const char*>(buffer.data()),
                                                                  size, baseDir );
            if ( !loaded )
                return std::unexpected( "Failed to parse glTF file: " + meshPath.string() + "\n" + err );

            if ( !warn.empty() )
                CMD_WARNING( "glTF Warning: " + asset->Path.string() + " - " + warn, cmd::ASSETSYSTEM );

            if ( !err.empty() )
                CMD_ERROR( "glTF Error: " + asset->Path.string() + " - " + err, cmd::ASSETSYSTEM );

            if ( model.meshes.empty() )
                return std::unexpected( "glTF file has no meshes: " + meshPath.string() );

            const auto& mesh = model.meshes.front();
            CMD_DMSG( std::to_string( mesh.primitives.size() ) );

            return data.release();
        } catch ( const nlohmann::json::exception& e )
        {
            return std::unexpected(
                "JSON parse error: " + std::string( e.what() ) + "\nFile: " + asset->Path.string() );
        }
    }
}
