#include "renderer/model.hpp"

#include <format>

#include "dbg/debug.hpp"
#include "renderer/resourcemanager.hpp"

namespace render
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    Model::Model( const assets::ModelData& data )
    {
        m_parts.reserve( data.Meshes.size() );

        for ( const auto& mesh: data.Meshes )
        {
            auto it = data.Materials.find( mesh.Slot );
            if ( it == data.Materials.end() )
                it = data.Materials.find( "default" );

            // Models made in code have no source file and get their materials from code
            if ( it == data.Materials.end() && !data.SourcePath.empty() )
                CMD_WARNING( std::format( "Model '{}' has no material for slot '{}'", data.SourcePath.string(),
                             mesh.Slot ), cmd::RENDERING );

            m_parts.push_back( Part{
                Mesh( g_Render->GetDevice(), mesh ),
                mesh.Slot,
                it != data.Materials.end() ? g_Resources->GetMaterial( it->second ) : g_Resources->GetErrorMaterial()
            } );
        }
    }

    //-----------------------------------------------------------------------------
    const std::vector<Model::Part>& Model::GetParts() const
    {
        return m_parts;
    }
}
