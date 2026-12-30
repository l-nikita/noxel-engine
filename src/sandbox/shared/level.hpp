#pragma once

#include <functional>

#include <glm/glm.hpp>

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

        using BoxFn = std::function<void( game::Entity&, const LevelBox& )>;

        // onBox: the client adds models here, the server must not load them
        void Load( game::Scene& scene, const BoxFn& onBox = {} );

        game::Entity& CreateLevelBox( game::Scene& scene, const LevelBox& box );
    };
}

