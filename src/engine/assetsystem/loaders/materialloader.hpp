#pragma once

#include <nlohmann/json.hpp>

#include "assetsystem/asset.hpp"
#include "assetsystem/iassetloader.hpp"
#include "assetsystem/materialdata.hpp"
#include "dbg/debug.hpp"

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
namespace assets::loaders
{
    //-----------------------------------------------------------------------------

    using MaterialDataLoad = std::expected<MaterialData*, AssetError>;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class MaterialLoader : public IAssetLoader<MaterialData>
    {
    public:
        ~MaterialLoader() override = default;

        MaterialDataLoad LoadImpl( fs::IFileSystem* fileSystem, const Asset* asset ) override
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
            auto data = std::make_unique<MaterialData>();
            data->AssetId = asset->Id;

            // 1. Find shader
            auto shaderAss = g_Assets->FindAsset( json[ "shader" ].get<std::string>(), Type::SHADER );
            if ( !shaderAss )
            {
                return std::unexpected(
                    AssetError{AssetErrorCode::DEPENDENCY_NOT_FOUND, "Shader asset is invalid", {}}
                );
            }

            data->Shader = shaderAss.value();

            // 2. Is cubemap?
            data->IsCubemap = json.contains( "is_cubemap" ) && json[ "is_cubemap" ].get<bool>();
\
            // 3. Find textures
            FindTextures( data.get(), json, asset );

            return data.release();
        }

    private:
        static void FindTextures( MaterialData* data, const nlohmann::json& json, const Asset* asset )
        {
            for ( const auto& [ paramName, param ]: json[ "parameters" ][ "textures" ].items() )
            {
                if ( param.is_number_integer() )
                {
                    data->TexturesParameters[ paramName ] = param.get<int>();
                } else if ( param.is_number_float() )
                {
                    data->TexturesParameters[ paramName ] = param.get<float>();
                } else if ( param.is_string() )
                {
                    const auto value = param.get<std::string>();

                    if ( const auto texture = g_Assets->FindAsset( value, Type::TEXTURE ) )
                        data->TexturesParameters[ paramName ] = texture.value();
                    else
                    {
                        data->TexturesParameters[ paramName ] = g_Assets->GetErrorAsset( Type::TEXTURE );
                        CMD_ERROR( "Texture not found: " + value + "\nMaterial: " + asset->Path.string(),
                                   cmd::ASSETSYSTEM );
                    }
                }
            }
        }
    };
}
