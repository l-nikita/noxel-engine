#include <cstdlib>
#include <memory>
#include <print>

#include "game/networkedgame.hpp"

#define CHECK(expr)                                               \
    if ( !( expr ) )                                              \
    {                                                             \
        std::println( "line {}: failed: {}", __LINE__, #expr );   \
        return false;                                             \
    }

constexpr float STEP = 1.0f / 60.0f;

static bool IsNear( const glm::vec3& a, const glm::vec3& b )
{
    return glm::distance( a, b ) < 0.001f;
}

// The same component on both sides
class Health final : public game::Component
{
public:
    static void Reflect( refl::Builder<Health>& type ) { type.Field<&Health::Value>( refl::NET ); }
    void OnDataChanged() override { ++Changes; }

    int Value = 100;
    int Changes = 0;
};

// Data on the server, something visible on the client
class Paint : public game::Component
{
public:
    static void Reflect( refl::Builder<Paint>& type ) { type.Field<&Paint::Color>( refl::NET ); }

    glm::vec3 Color = {};
};

class C_Paint final : public Paint
{
public:
    static void Reflect( refl::Builder<C_Paint>& type ) { type.Base<Paint>(); }
    void OnDataChanged() override { ++Changes; }

    int Changes = 0;
};

// Not registered on the client
class Forgotten final : public game::Component
{
public:
    static void Reflect( refl::Builder<Forgotten>& type ) { type.Field<&Forgotten::Value>( refl::NET ); }

    int Value = 0;
};

// No NET fields, the client never hears about it
class ServerOnly final : public game::Component
{
};

struct Person final : game::Entity
{
    static void Reflect( refl::Builder<Person>& type ) { type.Networked(); }
};

struct Crate final : game::Entity
{
    bool Open = false;
    float Mass = 5.0f;
    int Secret = 1; // stays on the server
    int Wrong = 1; // another type on the client

    static void Reflect( refl::Builder<Crate>& type )
    {
        type.Field<&Crate::Open>( refl::NET );
        type.Field<&Crate::Mass>( refl::NET );
        type.Field<&Crate::Wrong>( refl::NET );
        type.Field<&Crate::Secret>( refl::SAVE );
    }
};

struct Unknown final : game::Entity
{
    static void Reflect( refl::Builder<Unknown>& type ) { type.Networked(); }
};

struct C_Person final : game::Entity
{
    static inline int Created = 0;
    C_Person() { ++Created; }
};

struct C_Crate final : game::Entity
{
    static inline int Created = 0;
    static inline C_Crate* Last = nullptr;

    bool Open = false;
    float Mass = 0.0f;
    int Secret = 0;
    std::string Wrong = "untouched";

    glm::vec3 SpawnPosition = {};
    bool HadHealth = false;
    int Changes = 0;

    static void Reflect( refl::Builder<C_Crate>& type )
    {
        type.Field<&C_Crate::Open>( refl::NET );
        type.Field<&C_Crate::Mass>( refl::NET );
        type.Field<&C_Crate::Wrong>( refl::NET );
        type.Field<&C_Crate::Secret>( refl::NET ); // the server does not send it
    }

    void OnSpawn() override
    {
        ++Created;
        Last = this;
        SpawnPosition = GetPosition();
        HadHealth = HasComponent<Health>();
    }

    void OnDataChanged() override { ++Changes; }
};

struct TestServer final : game::Server
{
    using Server::GetScene;

    game::Entity* Player = nullptr;
    game::PlayerInput Input;

    template<typename T>
    T& Create( const glm::vec3& position = {} )
    {
        auto& entity = GetScene().CreateEntity<T>();
        entity.SetPosition( position );
        entity.Spawn();
        return entity;
    }

    void OnStart() override { Create<game::Entity>(); } // not networked

    game::Entity& OnPlayerJoin() override
    {
        Player = &Create<Person>( {10.0f, 0.0f, 0.0f} );
        return *Player;
    }

    void OnPlayerInput( game::Entity&, const game::PlayerInput& input ) override { Input = input; }
};

struct TestClient final : game::Client
{
    using Client::GetLocalPlayer;
    using Client::GetScene;

    game::PlayerInput Controls;

    void OnStart() override
    {
        RegisterEntity<Person, C_Person>();
        RegisterEntity<Crate, C_Crate>();
        RegisterComponent<Health>();
        RegisterComponent<Paint, C_Paint>();
    }

    game::PlayerInput OnInput() override { return Controls; }
    void OnUpdate( float ) override {}
};

struct TestApplication final : game::NetworkedGame
{
    TestServer* Server = nullptr;
    TestClient* Client = nullptr;

    void Initialize() override
    {
        // Nothing is running yet, like in the main menu
        HandleInput();
        FixedUpdate( STEP );

        auto server = std::make_unique<TestServer>();
        auto client = std::make_unique<TestClient>();
        Server = server.get();
        Client = client.get();

        StartServer( std::move( server ) );
        Connect( std::move( client ) );
    }
};

static bool TestReplication()
{
    TestApplication app;
    app.Initialize();
    auto& server = *app.Server;
    auto& client = *app.Client;

    // A new entity appears in its place, not flying from the origin
    client.Update( STEP, 0.0f );
    CHECK( C_Person::Created == 1 && client.GetLocalPlayer() );
    CHECK( client.GetScene().GetEntities().size() == 1 );
    CHECK( client.GetLocalPlayer() != server.Player );
    CHECK( IsNear( client.GetLocalPlayer()->GetPosition(), {10.0f, 0.0f, 0.0f} ) );

    server.Player->SetPosition( {20.0f, 0.0f, 0.0f} );
    app.FixedUpdate( STEP );
    client.Update( STEP, 0.5f );
    CHECK( C_Person::Created == 1 );
    CHECK( IsNear( client.GetLocalPlayer()->GetPosition(), {15.0f, 0.0f, 0.0f} ) );

    // The second crate takes the slot of the destroyed one, the client must not mix them up
    auto& crate = server.Create<Crate>();
    const auto slot = crate.GetId().Index;
    app.FixedUpdate( STEP );
    CHECK( C_Crate::Created == 1 );
    const auto first = C_Crate::Last->GetId();

    crate.Destroy();
    app.FixedUpdate( STEP );
    CHECK( server.Create<Crate>().GetId().Index == slot );
    app.FixedUpdate( STEP );
    client.Update( STEP, 1.0f );
    CHECK( C_Crate::Created == 2 && !client.GetScene().GetEntity( first ) );

    // No client class: a plain entity, the same for a plain one with a networked component
    const auto count = client.GetScene().GetEntities().size();
    server.Create<Unknown>();
    auto& plain = server.Create<game::Entity>( {5.0f, 0.0f, 0.0f} );
    plain.AddComponent<Health>().Value = 15;
    app.FixedUpdate( STEP );
    CHECK( client.GetScene().GetEntities().size() == count + 2 );

    auto& plainCopy = *client.GetScene().GetEntities().back();
    CHECK( plainCopy.GetComponent<Health>()->Value == 15 && plainCopy.GetScale() == glm::vec3( 1.0f ) );

    plain.SetScale( 3.0f );
    app.FixedUpdate( STEP );
    client.Update( STEP, 0.5f );
    CHECK( IsNear( plainCopy.GetScale(), glm::vec3( 2.0f ) ) );
    CHECK( IsNear( plainCopy.GetPosition(), {5.0f, 0.0f, 0.0f} ) );

    // Nothing to show anymore
    plain.RemoveComponent<Health>();
    app.FixedUpdate( STEP );
    client.Update( STEP, 1.0f );
    CHECK( client.GetScene().GetEntities().size() == count + 1 );

    // The player can die
    server.Player->Destroy();
    app.FixedUpdate( STEP );
    client.Update( STEP, 1.0f );
    CHECK( !client.GetLocalPlayer() );
    app.FixedUpdate( STEP );

    app.Shutdown();
    return true;
}

static bool TestFields()
{
    TestApplication app;
    app.Initialize();

    auto& crate = app.Server->Create<Crate>( {1.0f, 2.0f, 3.0f} );
    auto& health = crate.AddComponent<Health>();
    crate.Open = true;
    health.Value = 70;
    crate.AddComponent<ServerOnly>();
    app.FixedUpdate( STEP );

    // The position is known already in OnSpawn, the fields come right after it
    auto& copy = *C_Crate::Last;
    auto& copyHealth = *copy.GetComponent<Health>();
    CHECK( IsNear( copy.SpawnPosition, {1.0f, 2.0f, 3.0f} ) && copy.HadHealth );
    CHECK( copy.GetComponents().size() == 1 );
    CHECK( copy.Open && copy.Mass == 5.0f && copy.Changes == 1 );
    CHECK( copyHealth.Value == 70 && copyHealth.Changes == 1 );

    // Mistakes are reported, the fields stay as they were
    CHECK( copy.Secret == 0 && copy.Wrong == "untouched" );

    // Nothing changed, nobody is disturbed
    app.FixedUpdate( STEP );
    CHECK( copy.Changes == 1 && copyHealth.Changes == 1 );

    // Added on the fly. Paint on the server is C_Paint here
    auto& paint = crate.AddComponent<Paint>();
    paint.Color = {1.0f, 0.0f, 0.0f};
    app.FixedUpdate( STEP );
    CHECK( copy.HasComponent<C_Paint>() );
    auto& copyPaint = *copy.GetComponent<C_Paint>();
    CHECK( copyPaint.Color == paint.Color && copyPaint.Changes == 1 );
    paint.Color = {0.0f, 1.0f, 0.0f};
    app.FixedUpdate( STEP );
    CHECK( copyPaint.Color == paint.Color && copyPaint.Changes == 2 );
    CHECK( copy.Changes == 1 && copyHealth.Changes == 1 );

    crate.AddComponent<Forgotten>();
    app.FixedUpdate( STEP );
    app.FixedUpdate( STEP );
    CHECK( copy.GetComponents().size() == 2 && copy.Changes == 1 );

    // Only the owner of the changed field is told
    health.Value = 30;
    app.FixedUpdate( STEP );
    CHECK( copyHealth.Value == 30 && copyHealth.Changes == 2 && copy.Changes == 1 );

    crate.Open = false;
    crate.Mass = 6.0f;
    app.FixedUpdate( STEP );
    CHECK( !copy.Open && copy.Mass == 6.0f && copy.Changes == 2 && copyHealth.Changes == 2 );

    app.Shutdown();
    return true;
}

static bool TestRemovedComponents()
{
    TestApplication app;
    app.Initialize();

    auto& crate = app.Server->Create<Crate>();
    crate.AddComponent<Health>().Value = 70;
    crate.AddComponent<Paint>().Color = {1.0f, 0.0f, 0.0f};
    app.FixedUpdate( STEP );

    auto& copy = *C_Crate::Last;
    auto& local = copy.AddComponent<ServerOnly>(); // made by the client, the server can't remove it
    auto& copyPaint = *copy.GetComponent<C_Paint>();
    CHECK( copy.HasComponent<Health>() && copyPaint.Changes == 1 );

    // The other component doesn't notice anything
    crate.RemoveComponent<Health>();
    app.FixedUpdate( STEP );
    CHECK( !copy.HasComponent<Health>() );
    CHECK( copy.GetComponent<C_Paint>() == &copyPaint && copyPaint.Changes == 1 && copy.Changes == 1 );

    // Comes back before the client has drawn a frame
    crate.AddComponent<Health>().Value = 50;
    app.FixedUpdate( STEP );
    CHECK( copy.HasComponent<Health>() && copy.GetComponent<Health>()->Value == 50 );

    // One replaced by another, the number of fields is the same
    crate.RemoveComponent<Health>();
    app.FixedUpdate( STEP );
    crate.RemoveComponent<Paint>();
    crate.AddComponent<Health>().Value = 20;
    app.FixedUpdate( STEP );
    CHECK( !copy.HasComponent<C_Paint>() && copy.GetComponent<Health>()->Value == 20 );

    app.Client->Update( STEP, 1.0f );
    CHECK( copy.GetComponents().size() == 2 && copy.GetComponent<ServerOnly>() == &local );

    app.Shutdown();
    return true;
}

static bool TestInput()
{
    TestApplication app;
    app.Initialize();
    auto& controls = app.Client->Controls;
    const auto& received = app.Server->Input;

    // Pressed and released between two ticks: received by exactly one tick
    controls.Buttons = 1;
    app.HandleInput();
    controls.Buttons = 0;
    app.HandleInput();
    app.FixedUpdate( STEP );
    CHECK( received.Buttons == 1 );
    app.FixedUpdate( STEP );
    CHECK( received.Buttons == 0 );

    // Held: received by every tick, also when a frame has several of them
    controls.Buttons = 2;
    app.HandleInput();
    app.FixedUpdate( STEP );
    app.FixedUpdate( STEP );
    CHECK( received.Buttons == 2 );

    controls = {.Move = {0.0f, 100.0f}, .Yaw = 30.0f};
    app.HandleInput();
    app.FixedUpdate( STEP );
    CHECK( received.Move == glm::vec2( 0.0f, 1.0f ) && received.Yaw == 30.0f );

    app.Shutdown();
    return true;
}

int main()
{
    return TestReplication() && TestFields() && TestRemovedComponents() && TestInput() ? EXIT_SUCCESS : EXIT_FAILURE;
}
