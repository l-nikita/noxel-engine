#pragma once

#include "game/shared/component.hpp"
#include "physics/iphysicsworld.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    // Purpose: Physical body of an entity. Follows the entity when somebody moves it,
    //          dynamic bodies move the entity back.
    // NOTE: The entity scale does not change the shape.
    //-----------------------------------------------------------------------------
    class BodyComponent final : public Component
    {
        friend class Scene;

    public:
        explicit BodyComponent( const phys::BodyDesc& desc );

        // Empty before the spawn
        phys::BodyId GetBody() const noexcept { return m_body; }

        void OnSpawn() override;
        void OnDestroy() override;

    private:
        void MovePhysicsTransform( float dt );
        void UpdatePhysicsTransform();

    private:
        phys::BodyDesc m_desc;
        phys::BodyId m_body;

        // Where the body is, to notice that the entity was moved
        glm::vec3 m_bodyPosition = {};
        glm::quat m_bodyRotation = glm::identity<glm::quat>();
    };
}
