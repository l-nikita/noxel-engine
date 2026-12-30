#pragma once

#include <cstdint>

#include "physics/physics_shapes.hpp"

namespace phys
{
    //-----------------------------------------------------------------------------

    enum class BodyType
    {
        STATIC, // never moves
        KINEMATIC, // moved by the game, pushes dynamic bodies
        DYNAMIC, // moved by the physics
    };

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    struct BodyDesc
    {
        BodyShape Shape = BoxShape{};
        BodyType Type = BodyType::DYNAMIC;

        // Shape relative to the body
        glm::vec3 Offset = glm::vec3( 0.0f );
        glm::quat OffsetRotation = glm::identity<glm::quat>();

        // Returned by raycasts (e.g. BodyComponent keeps its EntityId here)
        std::uint64_t UserData = 0;
    };

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    struct BodyId
    {
        static constexpr std::uint32_t INVALID = 0xffffffff;

        std::uint32_t Value = INVALID;

        explicit operator bool() const noexcept { return Value != INVALID; }
        bool operator==( const BodyId& ) const = default;
    };
}
