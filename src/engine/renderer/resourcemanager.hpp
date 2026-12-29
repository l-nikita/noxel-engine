#pragma once

#include <map>
#include <memory>
#include <unordered_map>

#include "assetsystem/asset.hpp"
#include "renderer/material.hpp"
#include "renderer/rendersystem.hpp"

namespace render
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class ResourceManager final : public ISystem
    {
    public:
        SYSTEM_METADATA( RESOURCES, "ResourceManager", SysId::ASSET_SYSTEM, SysId::RENDER );

    public:
        SysInit Initialize() override;
        void Shutdown() override;

        // Never returns nullptr
        std::shared_ptr<Material> GetMaterial( const fs::Path& path );
        Diligent::RefCntAutoPtr<ITexture> GetTexture( const assets::Id& id, bool srgb );

        void FreeUnused();

    private:
        std::shared_ptr<Material> m_errorMaterial;

        std::unordered_map<assets::Id, std::shared_ptr<Material>> m_materials;
        std::map<std::pair<assets::Id, bool>, Diligent::RefCntAutoPtr<ITexture>> m_textures;
    };
}

extern render::ResourceManager* g_Resources;
