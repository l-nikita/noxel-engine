#pragma once

#include <memory>

#include "common.hpp"

namespace phys
{
    //-----------------------------------------------------------------------------

    class IPhysicsWorld;

    //-----------------------------------------------------------------------------
    // Set up once and shared by all physics worlds. Bodies live in IPhysicsWorld
    //-----------------------------------------------------------------------------
    class IPhysics : public ISystem
    {
    public:
        virtual std::unique_ptr<IPhysicsWorld> CreateWorld() = 0;
    };
}

extern phys::IPhysics* g_Physics;
