
#include "renderer/material.hpp"

#include <ranges>

#include "renderer/factory.hpp"
#include "assetsystem/iassetsystem.hpp"
#include "assetsystem/shaderdata.hpp"

namespace render
{
    using namespace Diligent;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    Material::Material( const assets::MaterialData& data )
        : m_shaderId( data.Shader ), m_texturesParams( data.TexturesParameters )
    {
        auto shaderData = g_Assets->LoadData<assets::ShaderData>( m_shaderId );
        assert( shaderData );

        auto factory = g_Render->GetFactory();

        const auto createError = [this, factory]( const std::string& paramName )
        {
            m_textures[ paramName ] = factory->CreateTexture( assets::ERROR_TEXTURE_ID );
        };

        for ( const auto& [ paramName, shaderParam ]: shaderData->Textures )
        {
            const auto it = data.TexturesParameters.find( paramName );

            if ( it == data.TexturesParameters.end() )
            {
                createError( paramName );
                continue;
            }

            const auto& matParam = it->second;

            if ( const auto* id = std::get_if<assets::Id>( &matParam ) )
            {
                const auto asset = g_Assets->GetAsset( *id );

                if ( !asset || asset->Type != assets::Type::TEXTURE )
                {
                    createError( paramName );
                    continue;
                }

                m_textures[ paramName ] = factory->CreateTexture( *id, shaderParam.Srgb );
                continue;
            }

            m_textures.erase( paramName );
        }

        m_factors = BuildMaterialFactors();
    }

    ITexture* Material::GetTexture( const std::string& name ) const
    {
        const auto it = m_textures.find( name );
        return it != m_textures.end() ? it->second.RawPtr() : nullptr;
    }

    const assets::Id& Material::GetShaderId() const
    {
        return m_shaderId;
    }

    const assets::MaterialParameters& Material::GetParameters() const
    {
        return m_texturesParams;
    }

    const CBMaterialFactors& Material::GetFactors() const
    {
        return m_factors;
    }

    CBMaterialFactors Material::BuildMaterialFactors()
    {
        CBMaterialFactors factors{};

        if ( GetTexture( "color" ) )
            factors.TextureMask |= MATERIAL_HAS_COLOR_MAP;

        if ( GetTexture( "normal" ) )
            factors.TextureMask |= MATERIAL_HAS_NORMAL_MAP;

        if ( GetTexture( "rough" ) )
            factors.TextureMask |= MATERIAL_HAS_ROUGH_MAP;

        if ( GetTexture( "metal" ) )
            factors.TextureMask |= MATERIAL_HAS_METAL_MAP;

        if ( GetTexture( "ao" ) )
            factors.TextureMask |= MATERIAL_HAS_AO_MAP;

        if ( GetTexture( "height" ) )
            factors.TextureMask |= MATERIAL_HAS_HEIGHT_MAP;

        for ( const auto& [ paramName, paramValue ]: GetParameters() )
        {
            const auto getFactor = [&]() -> std::optional<float>
            {
                if ( const auto value = std::get_if<float>( &paramValue ) )
                    return *value;

                if ( const auto value = std::get_if<int>( &paramValue ) )
                    return static_cast<float>(*value);

                return std::nullopt;
            };

            if ( paramName == "color" )
            {
                if ( const auto value = getFactor() )
                    factors.ColorFactor = glm::vec4( *value );
            } else if ( paramName == "normal" )
            {
                if ( const auto value = getFactor() )
                    factors.NormalFactor = *value;
            } else if ( paramName == "rough" )
            {
                if ( const auto value = getFactor() )
                    factors.RoughFactor = *value;
            } else if ( paramName == "metal" )
            {
                if ( const auto value = getFactor() )
                    factors.MetalFactor = *value;
            } else if ( paramName == "ao" )
            {
                if ( const auto value = getFactor() )
                    factors.AOFactor = *value;
            } else if ( paramName == "height" )
            {
                if ( const auto value = getFactor() )
                    factors.HeightFactor = *value;
            }
        }

        return factors;
    }
}
