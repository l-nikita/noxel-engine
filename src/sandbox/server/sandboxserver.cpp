#include "server/sandboxserver.hpp"

#include "game/shared/components/skycomponent.hpp"
#include "physics/iphysicsworld.hpp"
#include "server/entities/door.hpp"
#include "server/entities/lamp.hpp"
#include "server/entities/monkey.hpp"
#include "server/entities/player.hpp"
#include "shared/level.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void SandboxServer::OnStart()
    {
        m_level.Load( GetScene() );

        auto& sky = GetScene().CreateEntity<game::Entity>();
        sky.AddComponent<game::SkyComponent>( "materials/skybox.nmt" );
        sky.Spawn();

        auto& monkey = GetScene().CreateEntity<Monkey>();
        monkey.SetPosition( {0.0f, -3.0f, 1.0f} );
        monkey.Spawn();

        auto& door = GetScene().CreateEntity<Door>();
        door.SetPosition( {0.0f, -2.6f, 4.0f} );
        door.Spawn();

        auto& lamp = GetScene().CreateEntity<Lamp>();
        lamp.SetPosition( {-2.5f, -3.0f, 4.0f} );
        lamp.Spawn();

        GetScene().GetPhysics().OptimizeBroadPhase();
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    game::Entity& SandboxServer::OnPlayerJoin()
    {
        auto& player = GetScene().CreateEntity<Player>();
        player.SetPosition( {0.0f, 1.0f, 0.0f} );
        player.Spawn();

        return player;
    }

    void SandboxServer::OnPlayerInput( game::Entity& player, const game::PlayerInput& input )
    {
        static_cast<Player &>(player).SetInput( input );
    }
}
