#include "game/client/components/modelcomponent.hpp"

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
    ModelComponent::ModelComponent( std::shared_ptr<render::Model> model )
        : m_model( std::move( model ) )
    {
        assert( m_model );

        for ( const auto& part: m_model->GetParts() )
            m_materials.push_back( part.DefaultMaterial );
    }

    ModelComponent::ModelComponent( const fs::Path& modelPath )
    {
        m_model = g_Resources->GetModel( modelPath );
        assert( m_model );

        for ( const auto& part: m_model->GetParts() )
            m_materials.push_back( part.DefaultMaterial );
    }

    //-----------------------------------------------------------------------------
    void ModelComponent::SetMaterial( const std::shared_ptr<render::Material>& material )
    {
        assert( material );
        std::ranges::fill( m_materials, material );
    }

    void ModelComponent::SetMaterial( std::string_view slot, const std::shared_ptr<render::Material>& material )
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
    const render::Model& ModelComponent::GetModel() const
    {
        return *m_model;
    }

    const render::Material& ModelComponent::GetMaterial( std::size_t part ) const
    {
        return *m_materials[ part ];
    }
}
