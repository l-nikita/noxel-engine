#pragma once

#include <glm/glm.hpp>

#include "game/client/components/modelcomponent.hpp"
#include "renderer/resourcemanager.hpp"

namespace game
{
    class Entity;
    class Scene;
}

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
namespace sandbox
{
    constexpr auto LEVEL_METAL = "materials/metal/diamond_plate_007d/diamond_plate_007d.nmt";
    constexpr auto LEVEL_TILE = "materials/tile/tiles_012/tiles_012.nmt";

    class Level
    {
    public:
        struct LevelBox
        {
            glm::vec3 Position;
            glm::vec3 HalfExtents;
            const char* Material;
            float UvScale = 1.0f;
        };

        void Load( game::Scene& scene );
        std::shared_ptr<render::Model> CreateCube( float uvScale );

        game::Entity& CreateLevelBox( game::Scene& scene, const LevelBox& box );
    };
}

