#include "game/shared/scene.hpp"

#include <algorithm>
#include <iterator>

#include "physics/physicsworld.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    Scene::Scene() = default;

    Scene::~Scene()
    {
        const auto count = m_entities.size();
        for ( std::size_t i = 0; i < count; ++i )
        {
            m_entities[ i ]->OnDestroy();
        }
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void Scene::Update( float dt )
    {
        const auto count = m_entities.size();
        for ( std::size_t i = 0; i < count; ++i )
        {
            if ( auto& ent = m_entities[ i ]; ent->m_spawned && !ent->m_destroyed )
                ent->Update( dt );
        }

        RemoveDestroyed();
    }

    //-----------------------------------------------------------------------------
    void Scene::FixedUpdate( float dt )
    {
        const auto count = m_entities.size();
        for ( std::size_t i = 0; i < count; ++i )
        {
            if ( auto& ent = m_entities[ i ]; ent->m_spawned && !ent->m_destroyed )
                ent->FixedUpdate( dt );
        }

        RemoveDestroyed();

        if ( m_physics )
            m_physics->Update( dt );
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    Entity* Scene::GetEntity( EntityId id ) const noexcept
    {
        if ( id.Index >= m_slots.size() || m_slots[ id.Index ].Generation != id.Generation )
            return nullptr;

        auto* entity = m_slots[ id.Index ].Object;
        return entity && !entity->m_destroyed ? entity : nullptr;
    }

    //-----------------------------------------------------------------------------
    phys::PhysicsWorld& Scene::GetPhysics()
    {
        if ( !m_physics )
            m_physics = std::make_unique<phys::PhysicsWorld>();

        return *m_physics;
    }

    //-----------------------------------------------------------------------------
    EntityId Scene::AllocateId( Entity* entity )
    {
        if ( m_freeSlots.empty() )
        {
            m_freeSlots.push_back( static_cast<std::uint32_t>(m_slots.size()) );
            m_slots.emplace_back();
        }

        const auto index = m_freeSlots.back();
        m_freeSlots.pop_back();

        m_slots[ index ].Object = entity;
        return {index, m_slots[ index ].Generation};
    }

    //-----------------------------------------------------------------------------
    void Scene::RemoveDestroyed()
    {
        const auto dead = std::ranges::stable_partition( m_entities, []( const auto& ent )
        {
            return !ent->m_destroyed;
        } );

        const std::vector removed( std::make_move_iterator( dead.begin() ),
                                   std::make_move_iterator( dead.end() ) );
        m_entities.erase( dead.begin(), dead.end() );

        for ( const auto& ent: removed )
        {
            ent->OnDestroy();

            for ( const auto& comp: ent->m_components )
            {
                auto& component = *comp;
                std::erase( m_components[ typeid( component ) ], &component );
            }

            auto& [ object, generation ] = m_slots[ ent->m_id.Index ];
            object = nullptr;
            ++generation;

            m_freeSlots.push_back( ent->m_id.Index );
        }
    }
}
