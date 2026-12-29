#pragma once

#define TINYGLTF_NO_INCLUDE_STB_IMAGE
#define TINYGLTF_NO_INCLUDE_STB_IMAGE_WRITE

#include <stb_image.h>
#include <stb_image_write.h>
#include <tiny_gltf.h>

#include "meshbuilder.hpp"
#include "common/singleton.hpp"

namespace assets::utils
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class glTF : public Singleton<glTF>
    {
    public:
        template<typename T>
        T ReadAttribute(
            const tinygltf::Model& model,
            const tinygltf::Accessor& accessor,
            const std::size_t index )
        {
            const auto& view = model.bufferViews[ accessor.bufferView ];
            const auto& buffer = model.buffers[ view.buffer ];

            const auto stride = accessor.ByteStride( view );

            const auto* data = buffer.data.data()
                               + view.byteOffset
                               + accessor.byteOffset
                               + index * stride;

            T value{};
            std::memcpy( &value, data, sizeof( T ) );

            return value;
        }

        const tinygltf::Accessor* GetAccessor(
            const tinygltf::Model& model,
            const tinygltf::Primitive& primitive,
            const std::string& name )
        {
            const auto it = primitive.attributes.find( name );

            if ( it == primitive.attributes.end() )
                return nullptr;

            return &model.accessors[ it->second ];
        }

        MeshData LoadPrimitive( const tinygltf::Model& model, const tinygltf::Primitive& primitive )
        {
            MeshData mesh;

            const auto* positions = GetAccessor( model, primitive, "POSITION" );
            const auto* normals = GetAccessor( model, primitive, "NORMAL" );
            const auto* tangents = GetAccessor( model, primitive, "TANGENT" );
            const auto* uvs = GetAccessor( model, primitive, "TEXCOORD_0" );
            const auto* colors = GetAccessor( model, primitive, "COLOR_0" );

            if ( !positions )
                return mesh;

            mesh.Vertices.resize( positions->count );

            for ( std::size_t i = 0; i < positions->count; ++i )
            {
                auto& vertex = mesh.Vertices[ i ];

                vertex.Position = ReadAttribute<glm::vec3>(
                    model, *positions, i );

                vertex.Normal = normals
                                    ? ReadAttribute<glm::vec3>( model, *normals, i )
                                    : glm::vec3( 0.0f );

                vertex.UV = uvs
                                ? ReadAttribute<glm::vec2>( model, *uvs, i )
                                : glm::vec2( 0.0f );

                vertex.Color = glm::vec4( 1.0f );
                vertex.Tangent = glm::vec3( 0.0f );
                vertex.Bitangent = glm::vec3( 0.0f );

                if ( colors )
                {
                    if ( colors->type == TINYGLTF_TYPE_VEC3 )
                    {
                        vertex.Color = glm::vec4(
                            ReadAttribute<glm::vec3>( model, *colors, i ),
                            1.0f );
                    } else
                    {
                        vertex.Color = ReadAttribute<glm::vec4>(
                            model, *colors, i );
                    }
                }

                if ( tangents )
                {
                    const auto tangent = ReadAttribute<glm::vec4>(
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
                            mesh.Indices[ i ] = ReadAttribute<std::uint8_t>(
                                model, accessor, i );
                            break;

                        case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT:
                            mesh.Indices[ i ] = ReadAttribute<std::uint16_t>(
                                model, accessor, i );
                            break;

                        case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT:
                            mesh.Indices[ i ] = ReadAttribute<std::uint32_t>(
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
                MeshBuilder::Get().CalculateTangents( mesh.Vertices, mesh.Indices );

            return mesh;
        }
    };
}
