#include <algorithm>
#include <cstdlib>
#include <print>
#include <string>
#include <vector>

#include "game/shared/scene.hpp"

#define CHECK(expr)                                               \
    if ( !( expr ) )                                              \
    {                                                             \
        std::println( "line {}: failed: {}", __LINE__, #expr );   \
        return EXIT_FAILURE;                                      \
    }

using Log = std::vector<std::string>;

// Writes down every call it gets
class Recorder final : public game::Component
{
public:
    explicit Recorder( Log& log ) : m_log( log )
    {
    }

    void OnAttach() override { m_log.emplace_back( "attach" ); }
    void OnSpawn() override { m_log.emplace_back( "spawn" ); }
    void OnUpdate( float ) override { m_log.emplace_back( "update" ); }
    void OnFixedUpdate( float ) override { m_log.emplace_back( "fixed" ); }
    void OnDestroy() override { m_log.emplace_back( "destroy" ); }

private:
    Log& m_log;
};

// Adds enough components and entities on the first update to make the vectors reallocate
class Spawner final : public game::Component
{
public:
    explicit Spawner( Log& log ) : m_log( log )
    {
    }

    void OnUpdate( float ) override
    {
        if ( m_done )
            return;

        m_done = true;

        for ( int i = 0; i < 100; ++i )
        {
            GetOwner().AddComponent<Recorder>( m_log );

            auto& entity = GetOwner().GetScene().CreateEntity<game::Entity>();
            entity.AddComponent<Recorder>( m_log );
            entity.Spawn();
        }
    }

private:
    Log& m_log;
    bool m_done = false;
};

// Destroys its owner on the first update and creates another entity from OnDestroy
class SelfDestroyer final : public game::Component
{
public:
    void OnUpdate( float ) override { GetOwner().Destroy(); }
    void OnDestroy() override { GetOwner().GetScene().CreateEntity<game::Entity>(); }
};

int main()
{
    // Lifetime of a component
    {
        Log log;
        {
            game::Scene scene;
            auto& entity = scene.CreateEntity<game::Entity>();
            CHECK( &entity.GetScene() == &scene );

            auto& recorder = entity.AddComponent<Recorder>( log );
            CHECK( &recorder.GetOwner() == &entity );
            CHECK( entity.GetComponent<Recorder>() == &recorder );
            CHECK( !entity.HasComponent<Spawner>() );

            // Nothing runs before Spawn
            scene.FixedUpdate( 0.1f );
            scene.Update( 0.1f );

            entity.Spawn();
            scene.FixedUpdate( 0.1f );
            scene.Update( 0.1f );
        }
        CHECK( ( log == Log{"attach", "spawn", "fixed", "update", "destroy"} ) );
    }

    // An entity gets the same calls after its components, a component added in OnSpawn is spawned once
    {
        static Log log;
        struct Lamp final : game::Entity
        {
            void OnSpawn() override
            {
                log.emplace_back( "lamp spawn" );
                AddComponent<Recorder>( log );
            }
            void OnUpdate( float ) override { log.emplace_back( "lamp update" ); }
            void OnFixedUpdate( float ) override { log.emplace_back( "lamp fixed" ); }
            void OnDestroy() override { log.emplace_back( "lamp destroy" ); }
        };

        game::Scene scene;
        auto& lamp = scene.CreateEntity<Lamp>();
        lamp.Spawn();
        CHECK( scene.GetEntities().size() == 1 );
        scene.FixedUpdate( 0.1f );
        scene.Update( 0.1f );
        lamp.Destroy();
        scene.Update( 0.1f );
        CHECK( ( log == Log{"lamp spawn", "attach", "spawn", "fixed", "lamp fixed", "update", "lamp update",
                            "destroy", "lamp destroy"} ) );
    }

    // A component added to a spawned entity is spawned too
    {
        Log log;
        game::Scene scene;
        auto& entity = scene.CreateEntity<game::Entity>();
        entity.Spawn();
        entity.AddComponent<Recorder>( log );
        CHECK( ( log == Log{"attach", "spawn"} ) );
    }

    // Components and entities can be created during an update
    {
        Log log;
        game::Scene scene;
        auto& entity = scene.CreateEntity<game::Entity>();
        entity.AddComponent<Spawner>( log );
        entity.AddComponent<Recorder>( log ); // the loop must reach it after the reallocation
        entity.Spawn();
        scene.Update( 0.1f );
        CHECK( std::ranges::count( log, "update" ) == 1 ); // the new ones wait for the next frame

        log.clear();
        scene.Update( 0.1f );
        CHECK( log == Log( 201, "update" ) );
    }

    // A disabled component is not updated, but still gets OnSpawn and OnDestroy
    {
        Log log;
        {
            game::Scene scene;
            auto& entity = scene.CreateEntity<game::Entity>();
            entity.AddComponent<Recorder>( log ).SetEnabled( false );
            entity.Spawn();
            scene.Update( 0.1f );
        }
        CHECK( ( log == Log{"attach", "spawn", "destroy"} ) );
    }

    // An id stops working after Destroy, even when its place is taken again
    {
        Log log;
        game::Scene scene;
        CHECK( !game::EntityId{} );
        CHECK( !scene.GetEntity( {} ) );

        auto& entity = scene.CreateEntity<game::Entity>();
        auto& other = scene.CreateEntity<game::Entity>();
        entity.AddComponent<Recorder>( log );
        entity.Spawn();

        const auto id = entity.GetId();
        const auto otherId = other.GetId();
        CHECK( id && id != otherId );
        CHECK( scene.GetEntity( id ) == &entity );

        entity.Destroy();
        entity.Destroy();
        CHECK( !scene.GetEntity( id ) );
        CHECK( log.back() == "spawn" ); // deleted later

        scene.Update( 0.1f );
        CHECK( ( log == Log{"attach", "spawn", "destroy"} ) );
        CHECK( scene.GetEntity( otherId ) == &other );

        const auto newId = scene.CreateEntity<game::Entity>().GetId();
        CHECK( newId.Index == id.Index && newId != id );
        CHECK( scene.GetEntity( newId ) && !scene.GetEntity( id ) );
    }

    // A component can destroy its own entity in the middle of an update
    {
        Log log;
        game::Scene scene;
        auto& entity = scene.CreateEntity<game::Entity>();
        entity.AddComponent<SelfDestroyer>();
        entity.AddComponent<Recorder>( log );
        entity.Spawn();
        const auto id = entity.GetId();

        scene.Update( 0.1f );
        CHECK( !scene.GetEntity( id ) );
        CHECK( log.back() == "destroy" );

        log.clear();
        scene.Update( 0.1f );
        CHECK( log.empty() );
    }

    // A removed component is gone at once, but deleted only after the update
    {
        Log log;
        game::Scene scene;
        auto& entity = scene.CreateEntity<game::Entity>();
        auto& first = entity.AddComponent<Recorder>( log );
        entity.Spawn();

        entity.RemoveComponent<Recorder>();
        entity.RemoveComponent<Recorder>(); // nothing to remove
        CHECK( !entity.HasComponent<Recorder>() && first.IsRemoved() && !first.IsEnabled() );
        CHECK( ( log == Log{"attach", "spawn"} ) );

        // Can be replaced right away
        auto& second = entity.AddComponent<Recorder>( log );
        CHECK( entity.GetComponent<Recorder>() == &second );

        log.clear();
        scene.Update( 0.1f );
        CHECK( ( log == Log{"update", "destroy"} ) );
        CHECK( entity.GetComponents().size() == 1 );
        CHECK( scene.GetComponents<Recorder>().size() == 1 && scene.GetComponents<Recorder>().front() == &second );

        // Together with the entity: destroyed once
        log.clear();
        entity.RemoveComponent( second );
        entity.Destroy();
        scene.Update( 0.1f );
        CHECK( log == Log{"destroy"} );
    }

    // A component can remove itself and add another one from OnDestroy
    {
        static Log log;
        struct Fuse final : game::Component
        {
            void OnUpdate( float ) override { GetOwner().RemoveComponent( *this ); }
            void OnDestroy() override { GetOwner().AddComponent<Recorder>( log ); }
        };

        game::Scene scene;
        auto& entity = scene.CreateEntity<game::Entity>();
        entity.AddComponent<Fuse>();
        entity.Spawn();
        scene.Update( 0.1f );
        CHECK( !entity.HasComponent<Fuse>() && entity.HasComponent<Recorder>() );
        scene.Update( 0.1f );
        CHECK( ( log == Log{"attach", "spawn", "update"} ) );
    }

    // Components are listed by type and leave the list together with their entity
    {
        Log log;
        game::Scene scene;
        CHECK( scene.GetComponents<Recorder>().empty() );

        auto& first = scene.CreateEntity<game::Entity>();
        auto& second = scene.CreateEntity<game::Entity>();
        first.AddComponent<Recorder>( log );
        first.AddComponent<Spawner>( log );
        auto& recorder = second.AddComponent<Recorder>( log );

        CHECK( scene.GetComponents<Recorder>().size() == 2 );
        CHECK( scene.GetComponents<Spawner>().size() == 1 );

        first.Destroy();
        scene.Update( 0.1f );
        CHECK( scene.GetComponents<Spawner>().empty() );
        CHECK( scene.GetComponents<Recorder>().size() == 1 );
        CHECK( scene.GetComponents<Recorder>().front() == &recorder );
    }

    return EXIT_SUCCESS;
}
