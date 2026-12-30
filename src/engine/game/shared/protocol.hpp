#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "game/shared/entity.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------

    // Client -> server, every tick
    struct PlayerInput
    {
        glm::vec2 Move = glm::vec2( 0.0f ); // x = right, y = forward
        float Yaw = 0.0f; // degrees
        float Pitch = 0.0f;
        std::uint32_t Buttons = 0; // BUTTON_* bits, defined by the game
    };

    struct FieldState
    {
        std::string Component; // empty if the field belongs to the entity
        std::string Name;
        refl::Value Value;

        bool operator==( const FieldState& ) const = default;
    };

    // TODO: We send names every tick. Replace them with indices once we have real networking
    struct EntityState
    {
        EntityId Id; // server id, the client has its own
        std::string Class;
        glm::vec3 Position = glm::vec3( 0.0f );
        glm::quat Rotation = glm::identity<glm::quat>();
        glm::vec3 Scale = glm::vec3( 1.0f );
        std::vector<FieldState> Fields;
    };

    // Server -> client, every tick
    struct Snapshot
    {
        std::uint32_t Tick = 0;
        EntityId Player; // who we control
        std::vector<EntityState> Entities;
    };
}
