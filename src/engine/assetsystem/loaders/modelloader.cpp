#define TINYGLTF_IMPLEMENTATION

#include <map>
#include <spanstream>
#include <tuple>
#include <nlohmann/json.hpp>
#include <tiny_obj_loader.h>
#include <glm/gtc/type_ptr.hpp>

#include "assetsystem/loaders/modelloader.hpp"
#include "assetsystem/iassetsystem.hpp"
#include "assetsystem/utils/meshbuilder.hpp"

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
        data->Materials = json.value( "materials", decltype( data->Materials ){} );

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

        auto modelBuffer = readResult.value();

        // 3. Load model
        const auto loadResult = [&]() -> ModelDataLoad
        {
            if ( srcPath.extension() == ".glb" || srcPath.extension() == ".gltf" )
                return LoadGlTF( fileSystem, modelBuffer, srcPath, asset, std::move( data ) );

            if ( srcPath.extension() == ".obj" )
                return LoadObj( fileSystem, modelBuffer, srcPath, asset, std::move( data ) );

            return std::unexpected(
                AssetError{
                    AssetErrorCode::INVALID_FORMAT,
                    std::format( "Unsupported model format: {}", srcPath.string() ),
                    asset->Path
                }
            );
        };

        return loadResult();
    }

    ModelDataLoad ModelLoader::LoadGlTF( const fs::IFileSystem* fileSystem,
                                         const fs::ByteBuffer& buffer,
                                         const fs::Path& srcPath,
                                         const Asset* asset,
                                         std::unique_ptr<ModelData> data )
    {
        const auto invalidData = [&]( const std::string& reason )
        {
            return std::unexpected(
                AssetError{
                    AssetErrorCode::INVALID_DATA,
                    std::format( "Failed to load glTF model: {}\n{}", srcPath.string(), reason ),
                    asset->Path
                }
            );
        };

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
            return invalidData( err );

        if ( !warn.empty() )
            CMD_WARNING( "glTF Warning: " + asset->Path.string() + " - " + warn, cmd::ASSETSYSTEM );

        if ( !err.empty() )
            CMD_ERROR( "glTF Error: " + asset->Path.string() + " - " + err, cmd::ASSETSYSTEM );

        for ( const auto& mesh: model.meshes )
        {
            for ( const auto& primitive: mesh.primitives )
            {
                auto meshData = m_glTF.LoadPrimitive( model, primitive );

                // Primitive has no positions, there is nothing to draw
                if ( meshData.Indices.empty() )
                    continue;

                if ( primitive.material >= 0 && primitive.material < static_cast<int>(model.materials.size()) )
                    meshData.Slot = model.materials[ primitive.material ].name;

                data->Meshes.push_back( std::move( meshData ) );
            }
        }

        if ( data->Meshes.empty() )
            return invalidData( "Model has no meshes" );

        return data.release();
    }

    ModelDataLoad ModelLoader::LoadObj( const fs::IFileSystem* fileSystem,
                                        const fs::ByteBuffer& buffer,
                                        const fs::Path& srcPath,
                                        const Asset* asset,
                                        std::unique_ptr<ModelData> data )
    {
        const auto invalidData = [&]( const std::string& reason )
        {
            return std::unexpected(
                AssetError{
                    AssetErrorCode::INVALID_DATA,
                    std::format( "Failed to load OBJ model: {}\n{}", srcPath.string(), reason ),
                    asset->Path
                }
            );
        };

        tinyobj::attrib_t attrib;
        std::vector<tinyobj::shape_t> shapes;
        std::vector<tinyobj::material_t> materials;

        std::string err, warn;

        std::ispanstream stream( std::span( reinterpret_cast<const char*>(buffer.data()), buffer.size() ) );
        tinyobj::MaterialFileReader mtlReader( fileSystem->Absolute( srcPath ).parent_path().string() );

        if ( !tinyobj::LoadObj( &attrib, &shapes, &materials, &warn, &err, &stream, &mtlReader ) )
            return invalidData( err );

        if ( !warn.empty() )
            CMD_WARNING( "OBJ Warning: " + asset->Path.string() + " - " + warn, cmd::ASSETSYSTEM );

        const auto inRange = []( int index, std::size_t count )
        {
            return index < static_cast<int>(count);
        };

        // Every material of a shape becomes a separate mesh
        std::vector<std::pair<int, std::vector<tinyobj::index_t>>> parts;

        for ( const auto& shape: shapes )
        {
            std::map<int, std::vector<tinyobj::index_t>> byMaterial;

            // Faces are triangulated by the loader
            for ( std::size_t i = 0; i < shape.mesh.indices.size(); ++i )
                byMaterial[ shape.mesh.material_ids[ i / 3 ] ].push_back( shape.mesh.indices[ i ] );

            parts.append_range( byMaterial );
        }

        for ( const auto& [ materialId, indices ]: parts )
        {
            MeshData mesh;
            mesh.Indices.reserve( indices.size() );

            if ( materialId >= 0 )
                mesh.Slot = materials[ materialId ].name;

            // OBJ indexes every attribute separately, GPU needs one index per unique combination
            std::map<std::tuple<int, int, int>, std::uint32_t> uniqueVertices;

            for ( const auto& [ v, n, t ]: indices )
            {
                if ( v < 0 || !inRange( v, attrib.vertices.size() / 3 )
                     || !inRange( n, attrib.normals.size() / 3 )
                     || !inRange( t, attrib.texcoords.size() / 2 ) )
                    return invalidData( "Vertex index is out of range" );

                const auto [ it, inserted ] = uniqueVertices.try_emplace(
                    {v, n, t}, static_cast<std::uint32_t>(mesh.Vertices.size()) );

                if ( inserted )
                {
                    Vertex vertex{};
                    vertex.Position = glm::make_vec3( &attrib.vertices[ 3 * v ] );
                    vertex.Color = glm::vec4( glm::make_vec3( &attrib.colors[ 3 * v ] ), 1.0f );

                    if ( n >= 0 )
                        vertex.Normal = glm::make_vec3( &attrib.normals[ 3 * n ] );

                    // OBJ has V pointing up
                    if ( t >= 0 )
                        vertex.UV = {attrib.texcoords[ 2 * t ], 1.0f - attrib.texcoords[ 2 * t + 1 ]};

                    mesh.Vertices.push_back( vertex );
                }

                mesh.Indices.push_back( it->second );
            }

            // Normals are optional in OBJ, build smooth ones where they are missing
            for ( std::size_t i = 0; i + 2 < mesh.Indices.size(); i += 3 )
            {
                const auto& p0 = mesh.Vertices[ mesh.Indices[ i ] ].Position;
                const auto& p1 = mesh.Vertices[ mesh.Indices[ i + 1 ] ].Position;
                const auto& p2 = mesh.Vertices[ mesh.Indices[ i + 2 ] ].Position;
                const auto faceNormal = glm::cross( p1 - p0, p2 - p0 );

                for ( std::size_t j = i; j < i + 3; ++j )
                {
                    if ( indices[ j ].normal_index < 0 )
                        mesh.Vertices[ mesh.Indices[ j ] ].Normal += faceNormal;
                }
            }

            for ( auto& vertex: mesh.Vertices )
            {
                const float length = glm::length( vertex.Normal );
                vertex.Normal = length > 0.0f ? vertex.Normal / length : glm::vec3( 0.0f, 1.0f, 0.0f );
            }

            MeshBuilder::Get().CalculateTangents( mesh.Vertices, mesh.Indices );

            data->Meshes.push_back( std::move( mesh ) );
        }

        if ( data->Meshes.empty() )
            return invalidData( "Model has no meshes" );

        return data.release();
    }
}
