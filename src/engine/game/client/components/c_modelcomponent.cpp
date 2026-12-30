#include "game/client/components/c_modelcomponent.hpp"

#include <algorithm>
#include <cassert>
#include <format>

#include "dbg/debug.hpp"
#include "renderer/resourcemanager.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    C_ModelComponent::C_ModelComponent( std::shared_ptr<render::Model> model )
    {
        SetModel( std::move( model ) );
    }

    C_ModelComponent::C_ModelComponent( const fs::Path& modelPath )
    {
        SetModel( g_Resources->GetModel( modelPath ) );
    }

    void C_ModelComponent::OnDataChanged()
    {
        // NOTE: Server wins, this drops materials set by the client
        if ( !m_Model.empty() )
            SetModel( g_Resources->GetModel( m_Model ) );
        if ( !m_Material.empty() )
            SetMaterial( g_Resources->GetMaterial( m_Material ) );
    }

    //-----------------------------------------------------------------------------
    void C_ModelComponent::SetModel( std::shared_ptr<render::Model> model )
    {
        assert( model );
        m_model = std::move( model );

        m_materials.clear();
        for ( const auto& part: m_model->GetParts() )
            m_materials.push_back( part.DefaultMaterial );
    }

    //-----------------------------------------------------------------------------
    void C_ModelComponent::SetMaterial( const std::shared_ptr<render::Material>& material )
    {
        assert( material );
        std::ranges::fill( m_materials, material );
    }

    void C_ModelComponent::SetMaterial( std::string_view slot, const std::shared_ptr<render::Material>& material )
    {
        assert( material );

        bool found = false;
        for ( std::size_t i = 0; i < m_materials.size(); ++i )
        {
            if ( m_model->GetParts()[ i ].Slot != slot )
                continue;

            m_materials[ i ] = material;
            found = true;
        }

        if ( !found )
            CMD_WARNING( std::format( "Model has no material slot '{}'", slot ), cmd::RENDERING );
    }

    //-----------------------------------------------------------------------------
    const render::Model* C_ModelComponent::GetModel() const
    {
        return m_model.get();
    }

    const render::Material& C_ModelComponent::GetMaterial( std::size_t part ) const
    {
        return *m_materials[ part ];
    }
}
