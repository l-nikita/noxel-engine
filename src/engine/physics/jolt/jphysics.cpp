#include "physics/jolt/jphysics.hpp"
#include "jphysics_renderer.hpp"

#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/PhysicsSettings.h>

#include <cstdarg>
#include <iostream>
#include <string>
#include <thread>

#include "dbg/debug.hpp"
#include "physics/jolt/jphysicsworld.hpp"

namespace phys
{
    using namespace JPH;

    // Disable common warnings triggered by Jolt, you can use JPH_SUPPRESS_WARNING_PUSH / JPH_SUPPRESS_WARNING_POP to store and restore the warning state
    JPH_SUPPRESS_WARNINGS

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    static void TraceImpl( const char* inFMT, ... )
    {
        // Format the message
        va_list list;
        va_start( list, inFMT );
        char buffer[ 1024 ];
        vsnprintf( buffer, sizeof( buffer ), inFMT, list );
        va_end( list );

        CMD_INFO( buffer, cmd::PHYSICS );
    }

#ifdef JPH_ENABLE_ASSERTS

    static bool AssertFailedImpl( const char* inExpression, const char* inMessage, const char* inFile, uint inLine )
    {
        auto str = inFile + std::string( ":" ) + std::to_string( inLine ) + ": (" + inExpression + ") " + (
                       inMessage != nullptr ? inMessage : "" );
        FATAL_ERROR( str, cmd::PHYSICS );

        return true;
    };

#endif // JPH_ENABLE_ASSERTS

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    SysInit JoltPhysics::Initialize()
    {
        RegisterDefaultAllocator();

        Trace = TraceImpl;
        JPH_IF_ENABLE_ASSERTS( AssertFailed = AssertFailedImpl;
        )

        Factory::sInstance = new Factory();
        RegisterTypes();

        m_debugRenderer = new PhysicsDebugRenderer();

        const auto hardwareThreads = std::thread::hardware_concurrency();
        const auto workerThreads = hardwareThreads > 1 ? hardwareThreads - 1 : 1;

        m_tempAllocator = new TempAllocatorImpl( 10 * 1024 * 1024 );
        m_jobSystem = new JobSystemThreadPool( cMaxPhysicsJobs, cMaxPhysicsBarriers, workerThreads );

        return {};
    }

    void JoltPhysics::Shutdown()
    {
        UnregisterTypes();

        delete m_tempAllocator;
        delete m_jobSystem;

        delete Factory::sInstance;
        Factory::sInstance = nullptr;

        delete m_debugRenderer;
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    std::unique_ptr<IPhysicsWorld> JoltPhysics::CreateWorld()
    {
        return std::make_unique<JPhysicsWorld>( *this );
    }
}
