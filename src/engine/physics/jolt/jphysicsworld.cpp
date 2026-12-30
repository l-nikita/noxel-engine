#include "physics/jolt/jphysicsworld.hpp"

#include <Jolt/Physics/Body/BodyManager.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Renderer/DebugRenderer.h>

#include "dbg/debug.hpp"
#include "physics/jolt/jcharacter.hpp"
#include "physics/jolt/jphysics.hpp"

namespace phys
{
    using namespace JPH;

    static BodyID ToJolt( const BodyId body )
    {
        return BodyID( body.Value );
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    JPhysicsWorld::JPhysicsWorld( JoltPhysics& physics )
        : m_physics( physics )
    {
        constexpr uint cMaxBodies = 1024;
        constexpr uint cNumBodyMutexes = 0;
        constexpr uint cMaxBodyPairs = 1024;
        constexpr uint cMaxContactConstraints = 1024;

        m_system.Init( cMaxBodies,
                       cNumBodyMutexes,
                       cMaxBodyPairs,
                       cMaxContactConstraints,
                       m_broadPhaseLayerInterface,
                       m_objectVsBroadPhaseLayerFilter,
                       m_objectVsObjectLayerFilter );

        m_system.SetBodyActivationListener( &m_bodyActivationListener );
        m_system.SetContactListener( &m_contactListener );
    }

    JPhysicsWorld::~JPhysicsWorld()
    {
        BodyIDVector bodies;
        m_system.GetBodies( bodies );

        for ( const auto id: bodies )
            DestroyBody( BodyId{id.GetIndexAndSequenceNumber()} );
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void JPhysicsWorld::Update( const float dt )
    {
        PROF_START( "Physics::Update", "Physics" );

        constexpr auto cCollisionSteps = 1;

        // Step the world
        m_system.Update( dt, cCollisionSteps, &m_physics.GetTempAllocator(), &m_physics.GetJobSystem() );

        PROF_END( "Physics::Update" );
    }

    void JPhysicsWorld::Render()
    {
        PROF_START( "Physics::Render", "Physics" );

        BodyManager::DrawSettings drawSettings;
        drawSettings.mDrawShape = false;
        drawSettings.mDrawBoundingBox = true;
        drawSettings.mDrawCenterOfMassTransform = true;
        m_system.DrawBodies( drawSettings, DebugRenderer::sInstance );

        PROF_END( "Physics::Render" );
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void JPhysicsWorld::DestroyBody( const BodyId body )
    {
        auto& bodies = m_system.GetBodyInterface();
        const auto id = ToJolt( body );

        // Already destroyed
        if ( !bodies.IsAdded( id ) )
            return;

        bodies.RemoveBody( id );
        bodies.DestroyBody( id );
    }

    std::size_t JPhysicsWorld::GetBodyCount() const
    {
        return m_system.GetNumBodies();
    }

    //-----------------------------------------------------------------------------
    glm::vec3 JPhysicsWorld::GetPosition( const BodyId body ) const
    {
        return utils::GLM_Vec3_JPH( m_system.GetBodyInterface().GetPosition( ToJolt( body ) ) );
    }

    glm::quat JPhysicsWorld::GetRotation( const BodyId body ) const
    {
        return utils::GLM_Quat_JPH( m_system.GetBodyInterface().GetRotation( ToJolt( body ) ) );
    }

    void JPhysicsWorld::SetTransform( const BodyId body, const glm::vec3& position, const glm::quat& rotation )
    {
        auto& bodies = m_system.GetBodyInterface();
        const auto id = ToJolt( body );

        // Wake up everything that was lying on it, or it will hang in the air
        auto bounds = bodies.GetTransformedShape( id ).GetWorldSpaceBounds();
        bounds.ExpandBy( Vec3::sReplicate( 0.1f ) );
        bodies.ActivateBodiesInAABox( bounds, {}, {} );

        bodies.SetPositionAndRotation(
            id, utils::JPH_Vec3_GLM( position ), utils::JPH_Quat_GLM( glm::normalize( rotation ) ),
            EActivation::Activate );
    }

    void JPhysicsWorld::MoveKinematic( const BodyId body, const glm::vec3& position, const glm::quat& rotation,
                                       const float dt )
    {
        m_system.GetBodyInterface().MoveKinematic(
            ToJolt( body ), utils::JPH_Vec3_GLM( position ), utils::JPH_Quat_GLM( glm::normalize( rotation ) ), dt );
    }

    //-----------------------------------------------------------------------------
    glm::vec3 JPhysicsWorld::GetLinearVelocity( const BodyId body ) const
    {
        return utils::GLM_Vec3_JPH( m_system.GetBodyInterface().GetLinearVelocity( ToJolt( body ) ) );
    }

    void JPhysicsWorld::SetLinearVelocity( const BodyId body, const glm::vec3& velocity )
    {
        m_system.GetBodyInterface().SetLinearVelocity( ToJolt( body ), utils::JPH_Vec3_GLM( velocity ) );
    }

    void JPhysicsWorld::AddImpulse( const BodyId body, const glm::vec3& impulse )
    {
        m_system.GetBodyInterface().AddImpulse( ToJolt( body ), utils::JPH_Vec3_GLM( impulse ) );
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    std::optional<RayResult> JPhysicsWorld::Raycast( const glm::vec3& from, const glm::vec3& to ) const
    {
        const RRayCast ray( utils::JPH_Vec3_GLM( from ), utils::JPH_Vec3_GLM( to - from ) );

        RayCastResult hit;
        if ( !m_system.GetNarrowPhaseQuery().CastRay( ray, hit ) )
            return std::nullopt;

        return RayResult{
            .Body = {hit.mBodyID.GetIndexAndSequenceNumber()},
            .Position = utils::GLM_Vec3_JPH( ray.GetPointOnRay( hit.mFraction ) ),
            .Fraction = hit.mFraction,
            .UserData = m_system.GetBodyInterface().GetUserData( hit.mBodyID ),
        };
    }

    //-----------------------------------------------------------------------------
    std::unique_ptr<ICharacter> JPhysicsWorld::CreateCharacter( const CharacterDesc& desc, const glm::vec3& position )
    {
        return std::make_unique<JCharacter>( m_system, m_physics.GetTempAllocator(), desc, position );
    }

    //-----------------------------------------------------------------------------
    void JPhysicsWorld::OptimizeBroadPhase()
    {
        m_system.OptimizeBroadPhase();
    }
}
