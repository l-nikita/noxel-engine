#pragma once

#include <nlohmann/json.hpp>

#include "assetsystem/asset.hpp"
#include "assetsystem/iassetloader.hpp"
#include "assetsystem/shaderdata.hpp"

namespace assets::loaders
{
    //-----------------------------------------------------------------------------

    using ShaderDataLoad = std::expected<ShaderData*, AssetError>;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class ShaderLoader : public IAssetLoader<ShaderData>
    {
    public:
        ~ShaderLoader() override = default;

        ShaderDataLoad LoadImpl( fs::IFileSystem* fileSystem, const Asset* asset ) override
        {
            //-----------------------------------------------------------------------------
            // Parse asset
            auto parse = fileSystem->ReadText( asset->Path );
            if ( !parse )
            {
                return std::unexpected(
                    AssetError{AssetErrorCode::READ_FAILED, parse.error(), asset->Path}
                );
            }

            auto json = nlohmann::json::parse( parse.value() );

            //-----------------------------------------------------------------------------
            // Load data
            auto data = std::make_unique<ShaderData>();
            data->Name = json.value( "name", "" );
            data->SourceLanguage = json.value( "source_language", "" );

            // 1. Find shader sources
            if ( json.contains( "pixel_shader" ) )
                data->PixelShaderPath = json[ "pixel_shader" ].value( "file", "" );

            if ( json.contains( "vertex_shader" ) )
                data->VertexShaderPath = json[ "vertex_shader" ].value( "file", "" );

            const auto shaderDir = asset->Path.parent_path();
            if ( !data->PixelShaderPath.empty() )
                data->PixelShaderPath = ( shaderDir / data->PixelShaderPath ).lexically_normal();
            if ( !data->VertexShaderPath.empty() )
                data->VertexShaderPath = ( shaderDir / data->VertexShaderPath ).lexically_normal();

            if ( data->PixelShaderPath.empty() || data->VertexShaderPath.empty() )
            {
                return std::unexpected(
                    AssetError{
                        AssetErrorCode::INVALID_PARAMETER,
                        "Shader sources paths are missing",
                        asset->Path
                    }
                );
            }

            // 2. Load shader sources
            auto vsReadResult = g_FileSystem->ReadText( data->VertexShaderPath );
            if ( !vsReadResult )
            {
                return std::unexpected(
                    AssetError{
                        AssetErrorCode::READ_FAILED,
                        std::format( "Failed to read vertex shader source: {}\nError: {}",
                                     data->VertexShaderPath.string(), vsReadResult.error() ),
                        asset->Path
                    }
                );
            }

            data->VertexShaderSrc = vsReadResult.value();

            auto psReadResult = g_FileSystem->ReadText( data->PixelShaderPath );
            if ( !psReadResult )
            {
                return std::unexpected(
                    AssetError{
                        AssetErrorCode::READ_FAILED,
                        std::format( "Failed to read pixel shader source: {}\nError: {}",
                                     data->PixelShaderPath.string(), psReadResult.error() ),
                        asset->Path
                    }
                );
            }

            data->PixelShaderSrc = psReadResult.value();

            // 3. Setup shader's parameters
            // 3.1 Textures
            // "parameters": "textures"
            for ( const auto& [ paramName, paramVal ]: json[ "parameters" ][ "textures" ].items() )
            {
                auto varBind = paramVal.value( "var_bind", "" );
                auto varType = paramVal.value( "var_type", "" );
                auto defTex = paramVal.value( "def_texture", "" );

                data->Textures[ paramName ] = {
                    varBind,
                    varType,
                    defTex,
                    paramVal.value( "srgb", false )
                };
            }

            // 3.2 Samplers
            // "parameters": "samplers"
            for ( const auto& [ paramName, paramVal ]: json[ "parameters" ][ "samplers" ].items() )
            {
                auto minFilter = paramVal.value( "min_filter", "" );
                auto magFilter = paramVal.value( "mag_filter", "" );
                auto mipFilter = paramVal.value( "mip_filter", "" );
                auto addressU = paramVal.value( "address_u", "" );
                auto addressV = paramVal.value( "address_v", "" );
                auto addressW = paramVal.value( "address_w", "" );
                auto compFunc = paramVal.value( "comparison_func", "" );

                data->Samplers[ paramName ] = {
                    minFilter, magFilter, mipFilter,
                    addressU, addressV, addressW,
                    compFunc,
                };
            }

            return data.release();
        }
    };
}
