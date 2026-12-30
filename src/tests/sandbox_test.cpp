#include <algorithm>
#include <cstdlib>
#include <print>

#include "game/shared/scene.hpp"
#include "physics/jolt/jphysics.hpp"
#include "server/entities/player.hpp"
#include "server/sandboxserver.hpp"
#include "shared/buttons.hpp"
#include "shared/level.hpp"

using namespace sandbox;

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

static game::EntityState GetState( const game::Server& server, const std::string& className )
{
    const auto snapshot = server.MakeSnapshot();
    const auto it = std::ranges::find( snapshot.Entities, className, &game::EntityState::Class );
    return it != snapshot.Entities.end() ? *it : game::EntityState{};
}

// The server works without a window, renderer and engine
static bool TestServer()
{
    SandboxServer server;
    server.Start();
    const auto count = server.MakeSnapshot().Entities.size();
    CHECK( count > 0 );
    server.AddPlayer();

    const auto first = server.MakeSnapshot();
    CHECK( first.Entities.size() == count + 1 );
    CHECK( first.Player && first.Player == GetState( server, "sandbox::Player" ).Id );

    const auto monkey = GetState( server, "sandbox::Monkey" ).Position;
    for ( int i = 0; i < 60; ++i )
        server.FixedUpdate( STEP );

    CHECK( server.MakeSnapshot().Tick == first.Tick + 60 );
    CHECK( !IsNear( GetState( server, "sandbox::Monkey" ).Position, monkey, 0.5f ) );

    // Fell on the floor
    const auto start = GetState( server, "sandbox::Player" ).Position;
    CHECK( std::abs( start.y + 4.0f ) < 0.05f );

    // Forward is where the player looks, and a dishonest client is not faster: 7 m/s
    server.SetInput( {.Move = {0.0f, 100.0f}, .Yaw = -90.0f} );
    for ( int i = 0; i < 60; ++i )
        server.FixedUpdate( STEP );

    const auto moved = GetState( server, "sandbox::Player" ).Position - start;
    CHECK( moved.x < -5.5f && moved.x > -7.1f );
    CHECK( std::abs( moved.z ) < 0.05f );

    // One press is one jump, even if the button is held
    server.SetInput( {} );
    int takeoffs = 0;
    bool wasInAir = false;
    float top = start.y;
    for ( int i = 0; i < 120; ++i )
    {
        server.SetInput( {.Buttons = BUTTON_JUMP} );
        server.FixedUpdate( STEP );

        const auto height = GetState( server, "sandbox::Player" ).Position.y;
        const bool inAir = height > start.y + 0.2f;
        takeoffs += inAir && !wasInAir;
        wasInAir = inAir;
        top = std::max( top, height );
    }
    CHECK( takeoffs == 1 && !wasInAir );
    CHECK( top > start.y + 1.2f );

    return true;
}

static bool TestTeleport()
{
    game::Scene scene;
    Level level;
    level.Load( scene, {} );

    auto& player = scene.CreateEntity<Player>();
    player.SetPosition( {0.0f, -4.0f, 0.0f} );
    player.Spawn();
    for ( int i = 0; i < 30; ++i )
        scene.FixedUpdate( STEP );

    // In the air, so it has to fall on the floor in the new place
    player.SetPosition( {10.0f, -2.0f, -8.0f} );
    scene.FixedUpdate( STEP );
    CHECK( IsNear( player.GetPosition(), {10.0f, -2.0f, -8.0f} ) );

    for ( int i = 0; i < 60; ++i )
        scene.FixedUpdate( STEP );
    CHECK( IsNear( player.GetPosition(), {10.0f, -4.0f, -8.0f} ) );

    return true;
}

static bool TestDoor()
{
    SandboxServer server;
    server.Start();
    server.AddPlayer();

    const auto closed = GetState( server, "sandbox::Door" ).Position;
    const auto isOpen = [&] { return !IsNear( GetState( server, "sandbox::Door" ).Position, closed, 0.5f ); };
    const auto run = [&]( const int ticks, const game::PlayerInput& input )
    {
        for ( int i = 0; i < ticks; ++i )
        {
            server.SetInput( input );
            server.FixedUpdate( STEP );
        }
    };

    // Too far
    run( 60, {} );
    run( 1, {.Buttons = BUTTON_USE} );
    run( 60, {} );
    CHECK( !isOpen() );

    // The closed door stops the player
    run( 120, {.Move = {0.0f, 1.0f}} );
    CHECK( GetState( server, "sandbox::Player" ).Position.z < closed.z );

    // Looking away
    run( 1, {.Yaw = 180.0f, .Buttons = BUTTON_USE} );
    run( 60, {} );
    CHECK( !isOpen() );

    // Holding the button is one use
    run( 120, {.Buttons = BUTTON_USE} );
    CHECK( isOpen() );

    run( 60, {.Move = {0.0f, 1.0f}} );
    CHECK( GetState( server, "sandbox::Player" ).Position.z > closed.z + 1.0f );

    return true;
}

static bool TestLamp()
{
    SandboxServer server;
    server.Start();

    const auto get = [&]<typename T>( const std::string& component, const std::string& name )
    {
        for ( const auto& field: GetState( server, "sandbox::Lamp" ).Fields )
        {
            if ( field.Component == component && field.Name == name )
                return field.Value.cast<T>();
        }
        return T{};
    };
    const auto isOn = [&] { return get.operator()<bool>( "game::LightComponent", "m_On" ); };
    const auto color = [&] { return get.operator()<glm::vec3>( "game::LightComponent", "m_Color" ); };
    const auto material = [&] { return get.operator()<std::string>( "game::ModelComponent", "m_Material" ); };
    const auto wait = [&]
    {
        for ( int i = 0; i < 120; ++i )
            server.FixedUpdate( STEP );
    };

    CHECK( get.operator()<std::string>( "game::ModelComponent", "m_Model" ) == "models/monkey_smooth.nmdl" );

    server.FixedUpdate( STEP );
    const auto firstColor = color();
    const auto firstMaterial = material();
    CHECK( isOn() && !firstMaterial.empty() );

    wait();
    CHECK( isOn() && color() != firstColor );

    wait();
    wait();
    CHECK( !isOn() && material() != firstMaterial );

    return true;
}

int main()
{
    phys::JoltPhysics physics;
    g_Physics = &physics;

    if ( !physics.Initialize() )
        return EXIT_FAILURE;

    const bool passed = TestServer() && TestTeleport() && TestDoor() && TestLamp();

    physics.Shutdown();
    g_Physics = nullptr;

    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
