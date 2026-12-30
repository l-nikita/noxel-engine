#pragma once

#include <cstdint>

#include "game/shared/protocol.hpp"
#include "game/shared/scene.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    // Purpose: Server side of the game: logic and physics. Doesn't know anything
    //          about rendering, sound or keys.
    //-----------------------------------------------------------------------------
    class Server
    {
    public:
        virtual ~Server() = default;

        void Start();

        // TODO: Only one player for now, make it a list once we have real networking
        void AddPlayer();
        void SetInput( const PlayerInput& input );

        void FixedUpdate( float dt );
        Snapshot MakeSnapshot() const;

    protected:
        Scene& GetScene() noexcept { return m_scene; }

        virtual void OnStart() = 0;

        // Create an entity for the new player
        virtual Entity& OnPlayerJoin() = 0;

        // Called every tick before the scene is updated. Move is already clamped
        virtual void OnPlayerInput( Entity& player, const PlayerInput& input ) = 0;

    private:
        Scene m_scene;
        EntityId m_player;

        std::uint32_t m_tick = 0;
    };
}
