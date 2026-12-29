#include "renderer/resourcemanager.hpp"

#include <format>

#include "assetsystem/iassetsystem.hpp"
#include "dbg/debug.hpp"
#include "renderer/factory.hpp"

namespace render
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    SysInit ResourceManager::Initialize()
    {
        const auto shader = g_Assets->FindAsset( "shaders/geometrypass.nshader", assets::Type::SHADER );
        if ( !shader )
            return std::unexpected( "GeometryPass shader not found" );

        // Init error material
        assets::MaterialData data;
        data.Shader = *shader;
        data.TexturesParameters = {
            {"color", assets::ERROR_TEXTURE_ID},
            {"normal", 1.0f},
            {"rough", 1.0f},
            {"metal", 0.0f},
            {"ao", 1.0f},
            {"height", 0.0f},
        };

        m_errorMaterial = std::make_shared<Material>( data );

        // Init error model
        assets::ModelData modelData;
        modelData.Meshes.push_back( MeshBuilder::Get().CreateCube() );

        m_errorModel = std::make_shared<Model>( modelData );

        return {};
    }

    void ResourceManager::Shutdown()
    {
        m_errorModel.reset();
        m_errorMaterial.reset();
        m_models.clear();
        m_materials.clear();
        m_textures.clear();
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    std::shared_ptr<Model> ResourceManager::GetModel( const fs::Path& path )
    {
        const auto id = g_Assets->FindAsset( path, assets::Type::MODEL );
        if ( !id )
        {
            CMD_ERROR( "Model not found: " + path.string(), cmd::RENDERING );
            return m_errorModel;
        }

        if ( const auto it = m_models.find( *id ); it != m_models.end() )
            return it->second;

        const auto data = g_Assets->LoadData<assets::ModelData>( *id );
        const auto model = data ? std::make_shared<Model>( *data ) : m_errorModel;

        m_models.emplace( *id, model );
        return model;
    }

    //-----------------------------------------------------------------------------
    std::shared_ptr<Material> ResourceManager::GetMaterial( const fs::Path& path )
    {
        const auto id = g_Assets->FindAsset( path, assets::Type::MATERIAL );
        if ( !id )
        {
            CMD_ERROR( "Material not found: " + path.string(), cmd::RENDERING );
            return m_errorMaterial;
        }

        if ( const auto it = m_materials.find( *id ); it != m_materials.end() )
            return it->second;

        const auto data = g_Assets->LoadData<assets::MaterialData>( *id );
        const auto material = data ? std::make_shared<Material>( *data ) : m_errorMaterial;

        m_materials.emplace( *id, material );
        return material;
    }

    std::shared_ptr<Material> ResourceManager::GetErrorMaterial() const
    {
        return m_errorMaterial;
    }

    //-----------------------------------------------------------------------------
    Diligent::RefCntAutoPtr<ITexture> ResourceManager::GetTexture( const assets::Id& id, bool srgb )
    {
        auto& texture = m_textures[ {id, srgb} ];
        if ( !texture )
            texture = g_Render->GetFactory()->CreateTexture( id, srgb );

        return texture;
    }

    //-----------------------------------------------------------------------------
    void ResourceManager::FreeUnused()
    {
        const auto models = std::erase_if( m_models, [this]( const auto& item )
        {
            return item.second == m_errorModel || item.second.use_count() == 1;
        } );

        const auto materials = std::erase_if( m_materials, [this]( const auto& item )
        {
            return item.second == m_errorMaterial || item.second.use_count() == 1;
        } );

        const auto textures = std::erase_if( m_textures, []( const auto& item )
        {
            return item.second->GetReferenceCounters()->GetNumStrongRefs() == 1;
        } );

        CMD_INFO( std::format( "Unloaded models: {}, materials: {}, textures: {}", models, materials, textures ),
                  cmd::RENDERING );
    }
}
