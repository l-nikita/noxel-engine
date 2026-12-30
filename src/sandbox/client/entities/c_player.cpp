#include "client/entities/c_player.hpp"
#include "game/client/components//modelcomponent.hpp"
#include "renderer/resourcemanager.hpp"
#include "shared/level.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void C_Player::OnSpawn()
    {
        SetScale( glm::vec3( 0.3f, 1.0f, 0.3f ) );

        auto model = std::make_shared<render::Model>( MeshBuilder::Get().CreateCubeModel() );
        AddComponent<game::ModelComponent>( model ).SetMaterial( g_Resources->GetMaterial( LEVEL_METAL ) );
    }
}
