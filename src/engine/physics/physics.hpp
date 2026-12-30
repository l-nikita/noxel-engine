#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/TempAllocator.h>

#include "iphysics.hpp"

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
        SYSTEM_METADATA( PHYSICS, "Physics"  );

    public:
        SysInit Initialize() override;
        void Shutdown() override;

        JPH::TempAllocator& GetTempAllocator() const override
        {
            return *m_tempAllocator;
        }

        JPH::JobSystem& GetJobSystem() const override
        {
            return *m_jobSystem;
        }

    private:
        PhysicsDebugRenderer* m_debugRenderer = nullptr;

        JPH::TempAllocatorImpl* m_tempAllocator = nullptr;
        JPH::JobSystemThreadPool* m_jobSystem = nullptr;
    };
}
