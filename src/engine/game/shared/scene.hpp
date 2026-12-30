#pragma once

#include <memory>
#include <ranges>
#include <typeindex>
#include <unordered_map>
#include <vector>

#include "game/shared/entity.hpp"

namespace phys
{
    class IPhysicsWorld;
}

namespace game
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class Scene
    {
        friend class Entity;

    public:
        Scene();
        virtual ~Scene();

        void Update( float dt );
        void FixedUpdate( float dt );

        template<std::derived_from<Entity> T>
        T& CreateEntity()
        {
            auto ent = std::make_unique<T>();
            ent->m_type = refl::TypeOf<T>();
            ent->m_scene = this;
            ent->m_id = AllocateId( ent.get() );

            T& result = *ent;
            m_entities.push_back( std::move( ent ) );

            return result;
        }

        // Returns NULL if the entity is gone
        Entity* GetEntity( EntityId id ) const noexcept;

        // NOTE: Don't create entities while iterating
        const std::vector<std::unique_ptr<Entity>>& GetEntities() const noexcept { return m_entities; }

        // Exact type only, derived classes are not included
        // NOTE: Don't add components of the same type while iterating
        template<std::derived_from<Component> T>
        auto GetComponents() const
        {
            static const std::vector<Component*> empty;

            const auto it = m_components.find( typeid( T ) );
            const auto& components = it != m_components.end() ? it->second : empty;

            return components | std::views::transform( []( Component* comp )
            {
                return static_cast<T*>(comp);
            } );
        }

        // Created on first use
        phys::IPhysicsWorld& GetPhysics();

    private:
        EntityId AllocateId( Entity* entity );
        void RemoveDestroyed();
        void UnregisterComponent( Component& component );

    private:
        struct Slot
        {
            Entity* Object = nullptr;
            std::uint32_t Generation = 1;
        };

        std::vector<Slot> m_slots;
        std::vector<std::uint32_t> m_freeSlots;

        std::unordered_map<std::type_index, std::vector<Component*>> m_components;

        std::unique_ptr<phys::IPhysicsWorld> m_physics;
        std::vector<std::unique_ptr<Entity>> m_entities;
    };
}
