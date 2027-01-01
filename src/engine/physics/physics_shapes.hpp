#pragma once

#include <cstdint>
#include <variant>
#include <vector>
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

    // Triangles, for levels. Only static bodies can have it
    struct MeshShape
    {
        std::vector<glm::vec3> Vertices;
        std::vector<std::uint32_t> Indices;
    };

    using BodyShape = std::variant<BoxShape, SphereShape, CapsuleShape, MeshShape>;
}
