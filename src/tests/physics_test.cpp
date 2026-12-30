#include <cstdlib>
#include <memory>
#include <print>

#include "game/shared/scene.hpp"
#include "physics/physics.hpp"
#include "physics/physicsworld.hpp"

#define CHECK(expr)                                               \
    if ( !( expr ) )                                              \
    {                                                             \
        std::println( "line {}: failed: {}", __LINE__, #expr );   \
        return false;                                             \
    }

static JPH::BodyID CreateBall( game::Scene& scene )
{
    return scene.GetPhysics().CreateShapeSphere(
        {0.0f, 10.0f, 0.0f}, JPH::Quat::sIdentity(),
        JPH::RVec3::sZero(), JPH::Quat::sIdentity(),
        new JPH::SphereShapeSettings( 0.5f ) );
}

static float GetHeight( game::Scene& scene, const JPH::BodyID ball )
{
    return scene.GetPhysics().GetSystem()->GetBodyInterface().GetPosition( ball ).GetY();
}

static bool TestPhysics()
{
    auto first = std::make_unique<game::Scene>();
    game::Scene second;

    // Both balls start at the same point: in one world they would push each other apart
    const auto firstBall = CreateBall( *first );
    const auto secondBall = CreateBall( second );
    CHECK( &first->GetPhysics() != &second.GetPhysics() );

    // Only the updated scene moves
    for ( int i = 0; i < 30; ++i )
        first->FixedUpdate( 1.0f / 60.0f );

    const auto fallen = GetHeight( *first, firstBall );
    CHECK( fallen < 9.5f );
    CHECK( GetHeight( second, secondBall ) == 10.0f );

    for ( int i = 0; i < 30; ++i )
        second.FixedUpdate( 1.0f / 60.0f );

    CHECK( GetHeight( second, secondBall ) == fallen );

    // A scene takes only its own bodies with it
    first.reset();
    second.FixedUpdate( 1.0f / 60.0f );
    CHECK( GetHeight( second, secondBall ) < fallen );

    second.GetPhysics().MarkBodyForDestruction( secondBall );
    second.FixedUpdate( 1.0f / 60.0f );
    CHECK( second.GetPhysics().GetSystem()->GetNumBodies() == 0 );

    return true;
}

int main()
{
    phys::JoltPhysics physics;
    g_Physics = &physics;

    if ( !physics.Initialize() )
        return EXIT_FAILURE;

    const bool passed = TestPhysics();

    physics.Shutdown();
    g_Physics = nullptr;

    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
