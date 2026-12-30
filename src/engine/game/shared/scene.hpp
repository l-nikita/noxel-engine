#pragma once

#include <memory>
#include <ranges>
#include <typeindex>
#include <unordered_map>
#include <vector>

#include "game/shared/entity.hpp"

namespace phys
{
    class PhysicsWorld;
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
            ent->m_scene = this;
            ent->m_id = AllocateId( ent.get() );

            T& result = *ent;
            m_entities.push_back( std::move( ent ) );

            return result;
        }

        // nullptr if the entity is destroyed
        Entity* GetEntity( EntityId id ) const noexcept;

        // All components of exactly this type, derived ones are not included.
        // Do not add components of the same type while iterating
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

        // Created on the first call, a scene without physics costs nothing
        phys::PhysicsWorld& GetPhysics();

    private:
        EntityId AllocateId( Entity* entity );
        void RemoveDestroyed();

    private:
        struct Slot
        {
            Entity* Object = nullptr;
            std::uint32_t Generation = 1;
        };

        std::vector<Slot> m_slots;
        std::vector<std::uint32_t> m_freeSlots;

        std::unordered_map<std::type_index, std::vector<Component*>> m_components;

        // Before the entities: their components can use it until the very end
        std::unique_ptr<phys::PhysicsWorld> m_physics;

        std::vector<std::unique_ptr<Entity>> m_entities;
    };
}
