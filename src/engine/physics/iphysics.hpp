#pragma once

#include "common.hpp"

namespace JPH
{
    class JobSystem;
    class TempAllocator;
}

namespace phys
{
    //-----------------------------------------------------------------------------
    // Set up once and shared by all physics worlds. Bodies live in PhysicsWorld
    //-----------------------------------------------------------------------------
    class IPhysics : public ISystem
    {
    public:
        // shortcut: not thread-safe, give every world its own if they are ever updated in parallel
        virtual JPH::TempAllocator& GetTempAllocator() const = 0;
        virtual JPH::JobSystem& GetJobSystem() const = 0;
    };
}

extern phys::IPhysics* g_Physics;
