#pragma once

#include <glm/glm.hpp>

namespace phys
{
    //-----------------------------------------------------------------------------

    struct CharacterDesc
    {
        float Radius = 0.3f;
        float Height = 1.8f;
    };

    //-----------------------------------------------------------------------------
    // Capsule moved by the game, walks on slopes and stairs.
    // Raycasts and bodies do not see it.
    //-----------------------------------------------------------------------------
    class ICharacter
    {
    public:
        virtual ~ICharacter() = default;

        virtual void Update( float dt, const glm::vec3& gravity ) = 0;

        virtual glm::vec3 GetPosition() const = 0;
        virtual void SetPosition( const glm::vec3& position ) = 0;

        virtual glm::vec3 GetLinearVelocity() const = 0;
        virtual void SetLinearVelocity( const glm::vec3& velocity ) = 0;

        virtual bool IsOnGround() const = 0;
        virtual glm::vec3 GetGroundVelocity() = 0;
    };
}
