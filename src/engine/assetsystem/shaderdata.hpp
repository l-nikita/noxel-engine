#pragma once

#include <string>
#include <unordered_map>

#include "assetsystem/asset.hpp"
#include "filesystem/ifilesystem.hpp"

namespace assets
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    struct ShaderData : IAssetData
    {
        std::string Name;
        std::string SourceLanguage;

        fs::Path PixelShaderPath;
        std::string PixelShaderSrc;

        fs::Path VertexShaderPath;
        std::string VertexShaderSrc;

        struct TextureParam
        {
            std::string VarBind;
            std::string VarType;
            std::string DefaultTexture;
            bool Srgb = false;
        };

        std::unordered_map<std::string, TextureParam> Textures;

        struct SamplerParam
        {
            std::string MinFilter;
            std::string MagFilter;
            std::string MipFilter;

            std::string AddressU;
            std::string AddressV;
            std::string AddressW;

            std::string ComparisonFunc;
        };

        std::unordered_map<std::string, SamplerParam> Samplers;
    };
}
