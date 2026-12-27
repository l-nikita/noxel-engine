#pragma once

#include <limits>
#include <stb_image.h>

#include "assetsystem/asset.hpp"
#include "assetsystem/iassetloader.hpp"
#include "assetsystem/texturedata.hpp"

namespace assets::loaders
{
    //-----------------------------------------------------------------------------

    using TexDataLoad = std::expected<TextureData*, AssetError>;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class TextureLoader : public IAssetLoader<TextureData>
    {
    public:
        ~TextureLoader() override = default;

        TexDataLoad LoadImpl( fs::IFileSystem* fileSystem, const Asset* asset ) override
        {
            if ( asset->Id == ERROR_TEXTURE_ID )
                return CreateErrorTexture();

            //-----------------------------------------------------------------------------
            // Read data
            auto readResult = fileSystem->Read( asset->Path );
            if ( !readResult )
            {
                return std::unexpected(
                    AssetError{AssetErrorCode::READ_FAILED, readResult.error(), asset->Path}
                );
            }

            auto buffer = readResult.value();

            if ( buffer.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) )
            {
                return std::unexpected(
                    AssetError{AssetErrorCode::INVALID_DATA, "Texture file is too large", asset->Path}
                );
            }

            //-----------------------------------------------------------------------------
            // Load data
            auto data = std::make_unique<TextureData>();

            // 1. Load texture
            int channels;
            data->Image = stbi_load_from_memory(
                buffer.data(),
                static_cast<int>(buffer.size()),
                &data->Width,
                &data->Height,
                &channels,
                STBI_rgb_alpha );

            if ( !data->Image )
            {
                return std::unexpected(
                    AssetError{AssetErrorCode::INVALID_DATA, "Failed to decode texture", asset->Path}
                );
            }

            data->Channels = STBI_rgb_alpha;

            return data.release();
        }

        static TextureData* CreateErrorTexture()
        {
            constexpr int width = 16;
            constexpr int height = 16;
            constexpr int channels = 4;
            constexpr int checkerSize = 4;

            auto data = std::make_unique<TextureData>();
            data->Width = width;
            data->Height = height;
            data->Channels = channels;
            data->Image = static_cast<unsigned char*>(
                std::malloc( width * height * channels )
            );

            if ( !data->Image )
                return nullptr;

            for ( int y = 0; y < height; ++y )
            {
                for ( int x = 0; x < width; ++x )
                {
                    const bool magenta =
                            ( ( x / checkerSize ) + ( y / checkerSize ) ) % 2 == 0;

                    const int i = ( y * width + x ) * channels;

                    data->Image[ i + 0 ] = magenta ? 255 : 0;
                    data->Image[ i + 1 ] = 0;
                    data->Image[ i + 2 ] = magenta ? 255 : 0;
                    data->Image[ i + 3 ] = 255;
                }
            }

            return data.release();
        }
    };
}
