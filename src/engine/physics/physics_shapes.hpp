#pragma once

#include <variant>
#include <glm/glm.hpp>

namespace phys
{
    struct BoxShape
    {
        glm::vec3 HalfExtents = glm::vec3( 0.5f );
    };

    struct SphereShape
    {
        float Radius = 0.5f;
    };

    struct CapsuleShape
    {
        float Radius = 0.3f;
        float Height = 1.8f;
    };

    using BodyShape = std::variant<BoxShape, SphereShape, CapsuleShape>;
}
