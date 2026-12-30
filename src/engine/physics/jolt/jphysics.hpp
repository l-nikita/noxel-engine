#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/TempAllocator.h>

#include "physics/iphysics.hpp"

namespace phys
{
    //-----------------------------------------------------------------------------

    class PhysicsDebugRenderer;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class JoltPhysics final : public IPhysics
    {
    public:
        SYSTEM_METADATA( PHYSICS, "Physics" );

    public:
        SysInit Initialize() override;
        void Shutdown() override;

        std::unique_ptr<IPhysicsWorld> CreateWorld() override;

        // shortcut: not thread-safe, give every world its own if they are ever updated in parallel
        JPH::TempAllocator& GetTempAllocator() const
        {
            return *m_tempAllocator;
        }

        JPH::JobSystem& GetJobSystem() const
        {
            return *m_jobSystem;
        }

    private:
        PhysicsDebugRenderer* m_debugRenderer = nullptr;

        JPH::TempAllocatorImpl* m_tempAllocator = nullptr;
        JPH::JobSystemThreadPool* m_jobSystem = nullptr;
    };
}
