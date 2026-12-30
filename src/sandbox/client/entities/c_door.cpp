#include "client/entities/c_door.hpp"
#include "game/client/components/modelcomponent.hpp"
#include "renderer/resourcemanager.hpp"
#include "shared/door.hpp"
#include "shared/level.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void C_Door::OnSpawn()
    {
        SetScale( DOOR_HALF_EXTENTS );

        auto model = std::make_shared<render::Model>( MeshBuilder::Get().CreateCubeModel() );
        AddComponent<game::ModelComponent>( model );
    }

    void C_Door::OnDataChanged()
    {
        GetComponent<game::ModelComponent>()->SetMaterial(
            g_Resources->GetMaterial( m_open ? LEVEL_TILE : LEVEL_METAL ) );
    }
}
