#pragma once

#include <cstdint>
#include <functional>
#include <unordered_map>

#include "game/shared/protocol.hpp"
#include "game/shared/scene.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    // Purpose: Creates, moves and destroys client copies of the server entities
    //-----------------------------------------------------------------------------
    class ReplicatedEntities final
    {
    public:
        // Creates the client version of a server entity
        using CreateFn = std::function<Entity&( const EntityState& )>;

        // Adds missing components to an existing entity
        using AddComponentsFn = std::function<void( Entity&, const EntityState& )>;

        ReplicatedEntities( Scene& scene, CreateFn create, AddComponentsFn addComponents );

        void Apply( const Snapshot& snapshot );

        // alpha: 0 = previous snapshot, 1 = latest
        void Interpolate( float alpha );

        // Takes the server id, returns NULL if we don't have it
        Entity* Find( EntityId serverId ) const;

    private:
        struct Replica
        {
            EntityId Local;
            std::uint32_t Tick = 0;
            EntityState Previous;
            EntityState Current;
        };

        Scene& m_scene;
        CreateFn m_create;
        AddComponentsFn m_addComponents;

        std::unordered_map<std::uint64_t, Replica> m_replicas;
    };
}
