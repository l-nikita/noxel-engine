#include <array>

#include "shared/level.hpp"
#include "game/shared/scene.hpp"
#include "game/shared/components/bodycomponent.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    game::Entity& Level::CreateLevelBox( game::Scene& scene, const LevelBox& box )
    {
        auto& entity = scene.CreateEntity<game::Entity>();
        entity.SetPosition( box.Position );
        entity.AddComponent<game::BodyComponent>( phys::BodyDesc{
            .Shape = phys::BoxShape{box.HalfExtents},
            .Type = phys::BodyType::STATIC,
        } );

        entity.Spawn();
        return entity;
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void Level::Load( game::Scene& scene, const BoxFn& onBox )
    {
        constexpr std::array LEVEL_BOXES = {
            LevelBox{{0.0f, -3.0f, -5.0f}, glm::vec3( 1.0f ), LEVEL_METAL},
            LevelBox{{0.0f, -3.0f, 15.0f}, glm::vec3( 1.0f ), "materials/ground/ground_048/ground_048.nmt"},
            LevelBox{{-5.0f, -3.0f, -2.0f}, glm::vec3( 1.0f ), LEVEL_METAL},
            LevelBox{{5.0f, -3.0f, 10.0f}, {3.0f, 1.0f, 3.0f}, LEVEL_METAL},
            LevelBox{{0.0f, -5.0f, 0.0f}, {20.0f, 1.0f, 20.0f}, LEVEL_TILE, 8.0f},
        };

        for ( const auto& box: LEVEL_BOXES )
        {
            auto& entity = CreateLevelBox( scene, box );

            entity.SetScale( box.HalfExtents );
            if ( onBox )
                onBox( entity, box );
        }
    }
}
