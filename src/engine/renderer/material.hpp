#pragma once

#include <cstdint>
#include <glm/glm.hpp>

#include "assetsystem/materialdata.hpp"
#include "renderer/rendersystem.hpp"
#include "renderer/shader_cbuffers.hpp"

namespace render
{
    //-----------------------------------------------------------------------------

    struct MaterialData;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class Material final
    {
    public:
        explicit Material( const assets::MaterialData& data );

        ITexture* GetTexture( const std::string& name ) const;
        const assets::Id& GetShaderId() const;

        const assets::MaterialParameters& GetParameters() const;
        const CBMaterialFactors& GetFactors() const;

    public:
        // Created by GeometryPass on first use. Lives here to be released together with the material
        mutable Diligent::RefCntAutoPtr<IShaderResourceBinding> m_GeometryBinding;

    private:
        CBMaterialFactors BuildMaterialFactors();

    private:
        assets::Id m_shaderId;

        assets::MaterialParameters m_texturesParams;
        std::unordered_map<std::string, Diligent::RefCntAutoPtr<ITexture>> m_textures;

        CBMaterialFactors m_factors;
    };
}
