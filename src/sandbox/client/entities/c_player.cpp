#include "client/entities/c_player.hpp"
#include "game/client/components/c_modelcomponent.hpp"
#include "renderer/resourcemanager.hpp"
#include "shared/level.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void C_Player::OnSpawn()
    {
        auto model = std::make_shared<render::Model>( MeshBuilder::Get().CreateCubeModel() );
        AddComponent<game::C_ModelComponent>( model ).SetMaterial( g_Resources->GetMaterial( LEVEL_METAL ) );
    }
}
