#pragma once

#include <concepts>
#include <cstdint>
#include <memory>
#include <vector>

#include "component.hpp"
#include "common/transformable.hpp"

namespace game
{
    //-----------------------------------------------------------------------------

    class Scene;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    struct EntityId
    {
        std::uint32_t Index = 0;
        std::uint32_t Generation = 0;

        explicit operator bool() const noexcept { return Generation != 0; }
        bool operator==( const EntityId& ) const = default;
    };

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class Entity : public Transformable<Entity>
    {
        friend class Scene;

    public:
        virtual ~Entity() = default;

        EntityId GetId() const noexcept { return m_id; }
        Scene& GetScene() const noexcept { return *m_scene; }
        bool IsSpawned() const noexcept { return m_spawned; }

        void Destroy() noexcept { m_destroyed = true; }

        void Spawn()
        {
            m_spawned = true;

            const auto count = m_components.size();
            for ( std::size_t i = 0; i < count; ++i )
                m_components[ i ]->OnSpawn();
        }

        void Update( float dt )
        {
            const auto count = m_components.size();
            for ( std::size_t i = 0; i < count; ++i )
            {
                if ( auto& comp = m_components[ i ]; comp->IsEnabled() )
                    comp->OnUpdate( dt );
            }
        }

        void FixedUpdate( float dt )
        {
            const auto count = m_components.size();
            for ( std::size_t i = 0; i < count; ++i )
            {
                if ( auto& comp = m_components[ i ]; comp->IsEnabled() )
                    comp->OnFixedUpdate( dt );
            }
        }

        void OnDestroy()
        {
            const auto count = m_components.size();
            for ( std::size_t i = 0; i < count; ++i )
            {
                if ( auto& comp = m_components[ i ] )
                    comp->OnDestroy();
            }
        }

        template<std::derived_from<Component> T, typename... Args>
        T& AddComponent( Args&&... args )
        {
            auto comp = std::make_unique<T>(
                std::forward<Args>( args )...
            );
            comp->m_owner = this;

            T& result = *comp;

            m_components.push_back( std::move( comp ) );
            RegisterComponent( result );
            result.OnAttach();

            if ( m_spawned )
                result.OnSpawn();

            return result;
        }

        template<std::derived_from<Component> T>
        T* GetComponent() noexcept
        {
            for ( auto& comp: m_components )
            {
                if ( auto* result = dynamic_cast<T*>(comp.get()) )
                    return result;
            }

            return nullptr;
        }

        template<std::derived_from<Component> T>
        bool HasComponent() noexcept
        {
            return GetComponent<T>() != nullptr;
        }

    private:
        void RegisterComponent( Component& component );

    private:
        EntityId m_id;
        Scene* m_scene = nullptr;
        bool m_spawned = false;
        bool m_destroyed = false;

        std::vector<std::unique_ptr<Component>> m_components;
    };
}
