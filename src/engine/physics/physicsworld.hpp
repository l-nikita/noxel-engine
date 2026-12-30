#pragma once

#include <vector>
#include <glm/glm.hpp>
#include <Jolt/Jolt.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>

#include "common/utils.hpp"
#include "physics/physics_layers.hpp"
#include "physics/physics_listeners.hpp"

namespace phys
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class PhysicsWorld final
    {
    public:
        PhysicsWorld();
        ~PhysicsWorld();

        PhysicsWorld( const PhysicsWorld& ) = delete;
        PhysicsWorld& operator=( const PhysicsWorld& ) = delete;

        void Update( float dt );
        void Render();

        glm::vec3 GetGravity() const
        {
            return utils::GLM_Vec3_JPH( m_system.GetGravity() );
        }

        JPH::PhysicsSystem* GetSystem()
        {
            return &m_system;
        }

        void MarkBodyForDestruction( JPH::BodyID bodyID );
        void FlushPendingDestructions();

        // Shapes
        // TODO: Make structs instead of arguments

        JPH::BodyID CreateShapeBox(
            const JPH::RVec3& pos,
            const JPH::Quat& quat,
            const JPH::RVec3& offset,
            const JPH::Quat& quatOffset,
            const JPH::BoxShapeSettings* settings,
            JPH::EActivation activation = JPH::EActivation::Activate,
            JPH::EMotionType motionType = JPH::EMotionType::Dynamic,
            JPH::ObjectLayer layer = Layers::MOVING );

        JPH::BodyID CreateShapeSphere(
            const JPH::RVec3& pos,
            const JPH::Quat& quat,
            const JPH::RVec3& offset,
            const JPH::Quat& quatOffset,
            const JPH::SphereShapeSettings* settings,
            JPH::EActivation activation = JPH::EActivation::Activate,
            JPH::EMotionType motionType = JPH::EMotionType::Dynamic,
            JPH::ObjectLayer layer = Layers::MOVING );

        std::vector<JPH::BodyID> GetBodiesIDs()
        {
            return m_bodiesIDs;
        }

    private:
        std::vector<JPH::BodyID> m_bodiesIDs;
        std::vector<JPH::BodyID> m_bodiesToDestroy;

        BPLayerInterfaceImpl m_broadPhaseLayerInterface;
        ObjectVsBroadPhaseLayerFilterImpl m_objectVsBroadPhaseLayerFilter;
        ObjectLayerPairFilterImpl m_objectVsObjectLayerFilter;

        MyBodyActivationListener m_bodyActivationListener;
        MyContactListener m_contactListener;

        JPH::PhysicsSystem m_system;
    };
}
