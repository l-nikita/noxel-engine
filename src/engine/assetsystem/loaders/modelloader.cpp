#define TINYGLTF_IMPLEMENTATION

#include <nlohmann/json.hpp>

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
        auto modelBuffer = readResult.value();

        const auto baseDir = fileSystem->Absolute( srcPath ).parent_path().string();
        const auto size = static_cast<unsigned int>(modelBuffer.size());
        const bool isBinary = std::string_view( reinterpret_cast<const char*>(modelBuffer.data()), size )
                .starts_with( "glTF" );

        tinygltf::Model model;
        tinygltf::TinyGLTF loader;

        std::string err, warn;

        const bool loaded = isBinary
                                ? loader.LoadBinaryFromMemory( &model, &err, &warn, modelBuffer.data(), size, baseDir )
                                : loader.LoadASCIIFromString( &model, &err, &warn,
                                                              reinterpret_cast<const char*>(modelBuffer.data()),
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

        for ( const auto& mesh: model.meshes )
        {
            for ( const auto& primitive: mesh.primitives )
                data->Meshes.push_back( LoadPrimitive( model, primitive ) );
        }

        return data.release();
    }

    MeshData ModelLoader::LoadPrimitive( const tinygltf::Model& model, const tinygltf::Primitive& primitive )
    {
        MeshData mesh;

        const auto* positions = m_glTF.GetAccessor( model, primitive, "POSITION" );
        const auto* normals = m_glTF.GetAccessor( model, primitive, "NORMAL" );
        const auto* tangents = m_glTF.GetAccessor( model, primitive, "TANGENT" );
        const auto* uvs = m_glTF.GetAccessor( model, primitive, "TEXCOORD_0" );
        const auto* colors = m_glTF.GetAccessor( model, primitive, "COLOR_0" );

        if ( !positions )
            return mesh;

        mesh.Vertices.resize( positions->count );

        for ( std::size_t i = 0; i < positions->count; ++i )
        {
            auto& vertex = mesh.Vertices[ i ];

            vertex.Position = m_glTF.ReadAttribute<glm::vec3>(
                model, *positions, i );

            vertex.Normal = normals
                                ? m_glTF.ReadAttribute<glm::vec3>( model, *normals, i )
                                : glm::vec3( 0.0f );

            vertex.UV = uvs
                            ? m_glTF.ReadAttribute<glm::vec2>( model, *uvs, i )
                            : glm::vec2( 0.0f );

            vertex.Color = glm::vec4( 1.0f );
            vertex.Tangent = glm::vec3( 0.0f );
            vertex.Bitangent = glm::vec3( 0.0f );

            if ( colors )
            {
                if ( colors->type == TINYGLTF_TYPE_VEC3 )
                {
                    vertex.Color = glm::vec4(
                        m_glTF.ReadAttribute<glm::vec3>( model, *colors, i ),
                        1.0f );
                } else
                {
                    vertex.Color = m_glTF.ReadAttribute<glm::vec4>(
                        model, *colors, i );
                }
            }

            if ( tangents )
            {
                const auto tangent = m_glTF.ReadAttribute<glm::vec4>(
                    model, *tangents, i );

                vertex.Tangent = glm::vec3( tangent );

                vertex.Bitangent = glm::cross(
                                       vertex.Normal, vertex.Tangent ) * tangent.w;
            }
        }

        if ( primitive.indices >= 0 )
        {
            const auto& accessor = model.accessors[ primitive.indices ];

            mesh.Indices.resize( accessor.count );

            for ( std::size_t i = 0; i < accessor.count; ++i )
            {
                switch ( accessor.componentType )
                {
                    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE:
                        mesh.Indices[ i ] = m_glTF.ReadAttribute<std::uint8_t>(
                            model, accessor, i );
                        break;

                    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT:
                        mesh.Indices[ i ] = m_glTF.ReadAttribute<std::uint16_t>(
                            model, accessor, i );
                        break;

                    case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT:
                        mesh.Indices[ i ] = m_glTF.ReadAttribute<std::uint32_t>(
                            model, accessor, i );
                        break;

                    default:
                        throw std::runtime_error( "Invalid index type" );
                }
            }
        } else
        {
            mesh.Indices.resize( mesh.Vertices.size() );

            std::iota( mesh.Indices.begin(), mesh.Indices.end(), 0u );
        }

        if ( !tangents )
            utils::MeshBuilder::CalculateTangents( mesh.Vertices, mesh.Indices );

        return mesh;
    }
}
