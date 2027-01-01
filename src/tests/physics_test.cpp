#include <bit>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <print>

#include "game/shared/scene.hpp"
#include "game/shared/components/bodycomponent.hpp"
#include "physics/jolt/jphysics.hpp"

#define CHECK(expr)                                               \
    if ( !( expr ) )                                              \
    {                                                             \
        std::println( "line {}: failed: {}", __LINE__, #expr );   \
        return false;                                             \
    }

constexpr float STEP = 1.0f / 60.0f;

static bool IsNear( const glm::vec3& a, const glm::vec3& b, const float distance = 0.05f )
{
    return glm::distance( a, b ) < distance;
}

static bool TestWorlds()
{
    const phys::BodyDesc ball{.Shape = phys::SphereShape{0.5f}};
    const glm::vec3 start( 0.0f, 10.0f, 0.0f );

    auto first = std::make_unique<game::Scene>();
    game::Scene second;

    // Both balls start at the same point: in one world they would push each other apart
    const auto firstBall = first->GetPhysics().CreateBody( ball, start );
    const auto secondBall = second.GetPhysics().CreateBody( ball, start );
    CHECK( firstBall && secondBall );

    // Only the updated scene moves
    for ( int i = 0; i < 30; ++i )
        first->FixedUpdate( STEP );

    const auto fallen = first->GetPhysics().GetPosition( firstBall );
    CHECK( fallen.y < 9.5f );
    CHECK( second.GetPhysics().GetPosition( secondBall ) == start );

    for ( int i = 0; i < 30; ++i )
        second.FixedUpdate( STEP );

    CHECK( second.GetPhysics().GetPosition( secondBall ) == fallen );

    // A scene takes only its own bodies with it
    first.reset();
    second.FixedUpdate( STEP );
    CHECK( second.GetPhysics().GetPosition( secondBall ).y < fallen.y );

    second.GetPhysics().DestroyBody( secondBall );
    second.GetPhysics().DestroyBody( secondBall );
    CHECK( second.GetPhysics().GetBodyCount() == 0 );

    return true;
}

static bool TestBodies()
{
    game::Scene scene;
    auto& physics = scene.GetPhysics();

    // Thin boxes are fine, impossible shapes are reported
    CHECK( physics.CreateBody( {.Shape = phys::BoxShape{{5.0f, 0.01f, 5.0f}}, .Type = phys::BodyType::STATIC}, {} ) );
    CHECK( !physics.CreateBody( {.Shape = phys::SphereShape{-1.0f}}, {} ) );
    CHECK( !physics.CreateBody( {.Shape = phys::CapsuleShape{1.0f, 1.0f}}, {} ) );

    // Two triangles facing up
    const phys::MeshShape floor{
        .Vertices = {{-205.0f, 0.0f, -5.0f}, {-205.0f, 0.0f, 5.0f}, {-195.0f, 0.0f, 5.0f}, {-195.0f, 0.0f, -5.0f}},
        .Indices = {0, 1, 2, 0, 2, 3},
    };
    CHECK( physics.CreateBody( {.Shape = floor, .Type = phys::BodyType::STATIC}, {} ) );
    CHECK( !physics.CreateBody( {.Shape = floor, .Type = phys::BodyType::DYNAMIC}, {} ) );
    CHECK( !physics.CreateBody( {.Shape = phys::MeshShape{floor.Vertices, {0, 1, 4}}, .Type = phys::BodyType::STATIC}, {} ) );
    CHECK( !physics.CreateBody( {.Shape = phys::MeshShape{}, .Type = phys::BodyType::STATIC}, {} ) );

    const auto floorHit = physics.Raycast( {-200.0f, 5.0f, 1.0f}, {-200.0f, -5.0f, 1.0f} );
    CHECK( floorHit && IsNear( floorHit->Position, {-200.0f, 0.0f, 1.0f} ) );

    // The offset moves the shape, not the body
    const auto capsule = physics.CreateBody( {
                                                 .Shape = phys::CapsuleShape{0.5f, 2.0f},
                                                 .Type = phys::BodyType::STATIC,
                                                 .Offset = {0.0f, 1.0f, 0.0f},
                                                 .UserData = 42,
                                             }, {100.0f, 0.0f, 0.0f} );
    CHECK( IsNear( physics.GetPosition( capsule ), {100.0f, 0.0f, 0.0f} ) );

    const auto hit = physics.Raycast( {100.0f, 5.0f, 0.0f}, {100.0f, -5.0f, 0.0f} );
    CHECK( hit && hit->Body == capsule && hit->UserData == 42 );
    CHECK( IsNear( hit->Position, {100.0f, 2.0f, 0.0f} ) );
    CHECK( std::abs( hit->Fraction - 0.3f ) < 0.01f );
    CHECK( !physics.Raycast( {200.0f, 5.0f, 0.0f}, {200.0f, -5.0f, 0.0f} ) );

    const auto ball = physics.CreateBody( {.Shape = phys::SphereShape{}}, {0.0f, 50.0f, 0.0f} );
    physics.SetLinearVelocity( ball, {3.0f, 0.0f, 0.0f} );
    CHECK( IsNear( physics.GetLinearVelocity( ball ), {3.0f, 0.0f, 0.0f} ) );
    physics.AddImpulse( ball, {1000.0f, 0.0f, 0.0f} );
    CHECK( physics.GetLinearVelocity( ball ).x > 3.0f );

    return true;
}

static bool TestBodyComponent()
{
    game::Scene scene;
    auto& physics = scene.GetPhysics();

    const auto create = [&scene]( const phys::BodyType type, const glm::vec3& pos, const glm::vec3& halfExtents )
        -> game::Entity&
    {
        auto& entity = scene.CreateEntity<game::Entity>();
        entity.SetPosition( pos );
        entity.AddComponent<game::BodyComponent>( phys::BodyDesc{.Shape = phys::BoxShape{halfExtents}, .Type = type} );
        entity.Spawn();
        return entity;
    };

    // Kinematic lift with a crate on it
    auto& lift = create( phys::BodyType::KINEMATIC, {0.0f, 0.0f, 0.0f}, {2.0f, 0.5f, 2.0f} );
    auto& crate = create( phys::BodyType::DYNAMIC, {0.0f, 3.0f, 0.0f}, glm::vec3( 0.5f ) );

    for ( int i = 0; i < 120; ++i )
        scene.FixedUpdate( STEP );

    CHECK( IsNear( crate.GetPosition(), {0.0f, 1.0f, 0.0f} ) );
    CHECK( lift.GetPosition() == glm::vec3( 0.0f ) );

    for ( int i = 0; i < 60; ++i )
    {
        lift.SetPosition( lift.GetPosition() + glm::vec3( 0.0f, 2.0f * STEP, 0.0f ) );
        scene.FixedUpdate( STEP );
    }

    CHECK( IsNear( physics.GetPosition( lift.GetComponent<game::BodyComponent>()->GetBody() ), lift.GetPosition() ) );
    CHECK( IsNear( crate.GetPosition(), {0.0f, 3.0f, 0.0f}, 0.15f ) );

    // A ray finds the entity
    const auto hit = physics.Raycast( {0.0f, 10.0f, 0.0f}, {0.0f, 0.0f, 0.0f} );
    CHECK( hit && scene.GetEntity( std::bit_cast<game::EntityId>( hit->UserData ) ) == &crate );

    // The body goes away together with its component
    lift.RemoveComponent<game::BodyComponent>();
    scene.FixedUpdate( STEP );
    CHECK( physics.GetBodyCount() == 1 && scene.GetEntity( lift.GetId() ) );

    // Or together with the entity
    crate.Destroy();
    scene.FixedUpdate( STEP );
    CHECK( physics.GetBodyCount() == 0 );

    return true;
}

// Moving the entity is enough, whatever the body type is
static bool TestEntityMovesBody()
{
    game::Scene scene;
    auto& physics = scene.GetPhysics();

    const auto create = [&scene]( const phys::BodyType type, const glm::vec3& pos, const glm::vec3& halfExtents )
        -> game::Entity&
    {
        auto& entity = scene.CreateEntity<game::Entity>();
        entity.SetPosition( pos );
        entity.AddComponent<game::BodyComponent>( phys::BodyDesc{.Shape = phys::BoxShape{halfExtents}, .Type = type} );
        entity.Spawn();
        return entity;
    };
    const auto run = [&scene]( const int ticks )
    {
        for ( int i = 0; i < ticks; ++i )
            scene.FixedUpdate( STEP );
    };
    const auto getBody = []( game::Entity& entity ) { return entity.GetComponent<game::BodyComponent>()->GetBody(); };

    auto& floor = create( phys::BodyType::STATIC, {0.0f, 0.0f, 0.0f}, {5.0f, 0.5f, 5.0f} );
    auto& crate = create( phys::BodyType::DYNAMIC, {0.0f, 1.0f, 0.0f}, glm::vec3( 0.5f ) );

    // Long enough to fall asleep
    run( 180 );
    CHECK( IsNear( crate.GetPosition(), {0.0f, 1.0f, 0.0f} ) );

    // Dynamic: goes to the new place and falls from there
    crate.SetPosition( {3.0f, 5.0f, 0.0f} );
    run( 1 );
    CHECK( IsNear( crate.GetPosition(), {3.0f, 5.0f, 0.0f} ) );
    CHECK( IsNear( physics.GetPosition( getBody( crate ) ), crate.GetPosition() ) );
    run( 180 );
    CHECK( IsNear( crate.GetPosition(), {3.0f, 1.0f, 0.0f} ) );

    // Only rotated
    crate.SetRotation( glm::angleAxis( glm::radians( 90.0f ), TRANSFORM_UP ) );
    run( 1 );
    CHECK( std::abs( glm::dot( physics.GetRotation( getBody( crate ) ),
                               glm::angleAxis( glm::radians( 90.0f ), TRANSFORM_UP ) ) ) > 0.999f );
    run( 180 );

    // Static: the body follows, the crate that slept on it falls
    floor.SetPosition( {0.0f, -10.0f, 0.0f} );
    run( 30 );
    CHECK( physics.GetPosition( getBody( floor ) ) == floor.GetPosition() );
    CHECK( crate.GetPosition().y < 0.5f );
    run( 180 );
    CHECK( IsNear( crate.GetPosition(), {3.0f, -9.0f, 0.0f} ) );

    return true;
}

static bool TestCharacter()
{
    game::Scene scene;
    auto& physics = scene.GetPhysics();
    physics.CreateBody( {.Shape = phys::BoxShape{{20.0f, 1.0f, 20.0f}}, .Type = phys::BodyType::STATIC},
                        {0.0f, -1.0f, 0.0f} );
    physics.CreateBody( {.Shape = phys::BoxShape{{1.0f, 2.0f, 5.0f}}, .Type = phys::BodyType::STATIC},
                        {4.0f, 2.0f, 0.0f} );

    const auto character = physics.CreateCharacter( {.Radius = 0.3f, .Height = 1.7f}, {0.0f, 1.0f, 0.0f} );
    CHECK( !character->IsOnGround() );

    // Falls on the floor, then walks to the right until the wall at x = 3
    for ( int i = 0; i < 180; ++i )
    {
        auto velocity = character->GetLinearVelocity() + physics.GetGravity() * STEP;
        velocity.x = i < 60 ? 0.0f : 3.0f;
        if ( character->IsOnGround() )
            velocity.y = 0.0f;

        character->SetLinearVelocity( velocity );
        character->Update( STEP, physics.GetGravity() );
        scene.FixedUpdate( STEP );

        if ( i == 59 )
        {
            CHECK( character->IsOnGround() );
            CHECK( IsNear( character->GetPosition(), glm::vec3( 0.0f ) ) );
        }
    }

    CHECK( IsNear( character->GetPosition(), {2.7f, 0.0f, 0.0f}, 0.1f ) );
    CHECK( character->GetGroundVelocity() == glm::vec3( 0.0f ) );

    return true;
}

int main()
{
    phys::JoltPhysics physics;
    g_Physics = &physics;

    if ( !physics.Initialize() )
        return EXIT_FAILURE;

    const bool passed = TestWorlds() && TestBodies() && TestBodyComponent() && TestEntityMovesBody() && TestCharacter();

    physics.Shutdown();
    g_Physics = nullptr;

    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
