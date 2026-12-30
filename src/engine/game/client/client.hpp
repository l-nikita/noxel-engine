#pragma once

#include <concepts>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>

#include "game/client/replicatedentities.hpp"
#include "render/scenerenderer.hpp"
#include "game/shared/protocol.hpp"
#include "game/shared/scene.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    // Purpose: Client side of the game. Shows what the server decided and can
    //          only affect the game through player input.
    //-----------------------------------------------------------------------------
    class Client
    {
    public:
        Client();
        virtual ~Client() = default;

        void Start();

        // Called every frame
        void HandleInput();
        void Update( float dt, float alpha );
        void Render();

        // Called every tick
        PlayerInput TakeInput();
        void ApplySnapshot( const Snapshot& snapshot );

    protected:
        // Links a server class to its client version, e.g. RegisterEntity<Door, C_Door>()
        // NOTE: Forward declare the server class at file scope! Writing <class Door, C_Door>
        //  inside a function declares a new local class and the names won't match
        template<typename ServerClass, std::derived_from<Entity> ClientClass>
        void RegisterEntity()
        {
            m_classes[ refl::TypeName<ServerClass>() ] = []( Scene& scene ) -> Entity&
            {
                return scene.CreateEntity<ClientClass>();
            };
        }

        Scene& GetScene() noexcept { return m_scene; }

        // Entity controlled by the local player, can be NULL
        Entity* GetPlayer() const { return m_entities.Find( m_player ); }

        virtual void OnStart() = 0;

        // Sample the controls. Buttons are the ones held or pressed this frame
        virtual PlayerInput OnInput() = 0;

        // Entities are already interpolated at this point
        virtual void OnUpdate( float dt ) = 0;

    private:
        Entity& ReplicateEntity( const EntityState& state );

    private:
        Scene m_scene;
        SceneRenderer m_sceneRenderer;

        ReplicatedEntities m_entities;
        std::unordered_map<std::string, std::function<Entity&( Scene& )>> m_classes;
        EntityId m_player; // server id

        PlayerInput m_input;
        std::uint32_t m_pressedButtons = 0; // accumulated since the last tick
    };
}
