#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Character/CharacterVirtual.h>

#include "physics/icharacter.hpp"

namespace phys
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class JCharacter final : public ICharacter
    {
    public:
        JCharacter( JPH::PhysicsSystem& system, JPH::TempAllocator& tempAllocator,
                    const CharacterDesc& desc, const glm::vec3& position );

        void Update( float dt, const glm::vec3& gravity ) override;

        glm::vec3 GetPosition() const override;
        void SetPosition( const glm::vec3& position ) override;

        glm::vec3 GetLinearVelocity() const override;
        void SetLinearVelocity( const glm::vec3& velocity ) override;

        bool IsOnGround() const override;
        glm::vec3 GetGroundVelocity() override;

    private:
        JPH::PhysicsSystem& m_system;
        JPH::TempAllocator& m_tempAllocator;

        JPH::Ref<JPH::CharacterVirtual> m_character;
    };
}
