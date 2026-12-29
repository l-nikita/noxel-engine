#pragma once

#define TINYGLTF_NO_INCLUDE_STB_IMAGE
#define TINYGLTF_NO_INCLUDE_STB_IMAGE_WRITE

#include <stb_image.h>
#include <stb_image_write.h>
#include <tiny_gltf.h>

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
    };
}
