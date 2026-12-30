#include "physics/physicsworld.hpp"

#include <algorithm>
#include <cassert>
#include <Jolt/Physics/Body/BodyManager.h>
#include <Jolt/Renderer/DebugRenderer.h>

#include "dbg/debug.hpp"
#include "physics/iphysics.hpp"

namespace phys
{
    using namespace JPH;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    PhysicsWorld::PhysicsWorld()
    {
        assert( g_Physics );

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

    PhysicsWorld::~PhysicsWorld()
    {
        FlushPendingDestructions();

        auto& iBody = m_system.GetBodyInterface();
        for ( auto& bodyID: m_bodiesIDs )
        {
            iBody.RemoveBody( bodyID );
            iBody.DestroyBody( bodyID );
        }
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void PhysicsWorld::Update( const float dt )
    {
        PROF_START( "Physics::Update", "Physics" );

        constexpr auto cCollisionSteps = 1;

        // Step the world
        m_system.Update( dt, cCollisionSteps, &g_Physics->GetTempAllocator(), &g_Physics->GetJobSystem() );
        FlushPendingDestructions();

        PROF_END( "Physics::Update" );
    }

    void PhysicsWorld::Render()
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
    void PhysicsWorld::MarkBodyForDestruction( const BodyID bodyID )
    {
        for ( auto& bodyToDestroyID: m_bodiesToDestroy )
            if ( bodyToDestroyID == bodyID )
                return;

        m_bodiesToDestroy.push_back( bodyID );
    }

    void PhysicsWorld::FlushPendingDestructions()
    {
        auto& iBody = m_system.GetBodyInterface();
        for ( auto& bodyID: m_bodiesToDestroy )
        {
            iBody.RemoveBody( bodyID );
            iBody.DestroyBody( bodyID );

            if ( auto it = std::ranges::remove( m_bodiesIDs, bodyID ).begin(); it != m_bodiesIDs.end() )
                m_bodiesIDs.erase( it, m_bodiesIDs.end() );
        }

        m_bodiesToDestroy.clear();
    }
}
