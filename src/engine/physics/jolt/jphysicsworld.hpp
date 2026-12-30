#pragma once

#include <glm/glm.hpp>
#include <Jolt/Jolt.h>
#include <Jolt/Physics/PhysicsSystem.h>

#include "physics/iphysicsworld.hpp"
#include "physics/jolt/jphysics_listeners.hpp"
#include "physics/jolt/jphysics_layers.hpp"
#include "physics/jolt/jphysics_utils.hpp"

namespace phys
{
    //-----------------------------------------------------------------------------

    class JoltPhysics;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class JPhysicsWorld final : public IPhysicsWorld
    {
    public:
        explicit JPhysicsWorld( JoltPhysics& physics );
        ~JPhysicsWorld() override;

        JPhysicsWorld( const JPhysicsWorld& ) = delete;
        JPhysicsWorld& operator=( const JPhysicsWorld& ) = delete;

        void Update( float dt ) override;
        void Render() override;

        glm::vec3 GetGravity() const override
        {
            return utils::GLM_Vec3_JPH( m_system.GetGravity() );
        }

        JPH::PhysicsSystem* GetSystem()
        {
            return &m_system;
        }

        BodyId CreateBody( const BodyDesc& desc, const glm::vec3& position, const glm::quat& rotation ) override;
        void DestroyBody( BodyId body ) override;
        std::size_t GetBodyCount() const override;

        glm::vec3 GetPosition( BodyId body ) const override;
        glm::quat GetRotation( BodyId body ) const override;
        void SetTransform( BodyId body, const glm::vec3& position, const glm::quat& rotation ) override;
        void MoveKinematic( BodyId body, const glm::vec3& position, const glm::quat& rotation, float dt ) override;

        glm::vec3 GetLinearVelocity( BodyId body ) const override;
        void SetLinearVelocity( BodyId body, const glm::vec3& velocity ) override;
        void AddImpulse( BodyId body, const glm::vec3& impulse ) override;

        std::optional<RayResult> Raycast( const glm::vec3& from, const glm::vec3& to ) const override;

        std::unique_ptr<ICharacter> CreateCharacter( const CharacterDesc& desc, const glm::vec3& position ) override;

        void OptimizeBroadPhase() override;

    private:
        JoltPhysics& m_physics;

        BPLayerInterfaceImpl m_broadPhaseLayerInterface;
        ObjectVsBroadPhaseLayerFilterImpl m_objectVsBroadPhaseLayerFilter;
        ObjectLayerPairFilterImpl m_objectVsObjectLayerFilter;

        MyBodyActivationListener m_bodyActivationListener;
        MyContactListener m_contactListener;

        JPH::PhysicsSystem m_system;
    };
}
