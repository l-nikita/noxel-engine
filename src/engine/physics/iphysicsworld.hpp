#pragma once


#include <memory>
#include <optional>
#include <variant>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "physics/icharacter.hpp"
#include "physics/physisc_body.hpp"

namespace phys
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------

    struct RayResult
    {
        BodyId Body;
        glm::vec3 Position = glm::vec3( 0.0f );
        float Fraction = 0.0f;
        std::uint64_t UserData = 0;
    };

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class IPhysicsWorld
    {
    public:
        virtual ~IPhysicsWorld() = default;

        virtual void Update( float dt ) = 0;
        virtual void Render() = 0;

        virtual glm::vec3 GetGravity() const = 0;

        virtual BodyId CreateBody( const BodyDesc& desc, const glm::vec3& position,
                                   const glm::quat& rotation = glm::identity<glm::quat>() ) = 0;
        virtual void DestroyBody( BodyId body ) = 0;
        virtual std::size_t GetBodyCount() const = 0;

        virtual glm::vec3 GetPosition( BodyId body ) const = 0;
        virtual glm::quat GetRotation( BodyId body ) const = 0;

        // Teleports the body, keeps its velocity
        virtual void SetTransform( BodyId body, const glm::vec3& position, const glm::quat& rotation ) = 0;

        // Moves a kinematic body so that it arrives after the next update and pushes others on the way
        virtual void MoveKinematic( BodyId body, const glm::vec3& position, const glm::quat& rotation, float dt ) = 0;

        virtual glm::vec3 GetLinearVelocity( BodyId body ) const = 0;
        virtual void SetLinearVelocity( BodyId body, const glm::vec3& velocity ) = 0;
        virtual void AddImpulse( BodyId body, const glm::vec3& impulse ) = 0;

        virtual std::optional<RayResult> Raycast( const glm::vec3& from, const glm::vec3& to ) const = 0;

        virtual std::unique_ptr<ICharacter> CreateCharacter( const CharacterDesc& desc, const glm::vec3& position ) = 0;

        // Call after creating many bodies at once
        virtual void OptimizeBroadPhase() = 0;
    };
}
