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
        // Only needed for special behavior, components work without it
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

        // Same for components, e.g. RegisterComponent<LightComponent, C_LightComponent>()
        // The client adds them by itself when the server does, don't add them in OnSpawn
        template<std::derived_from<Component> ServerClass, std::derived_from<ServerClass> ClientClass = ServerClass>
        void RegisterComponent()
        {
            m_componentClasses[ refl::TypeName<ServerClass>() ] = []( Entity& entity )
            {
                entity.AddComponent<ClientClass>();
            };
        }

        Scene& GetScene() noexcept { return m_scene; }

        // Entity controlled by the local player, can be NULL
        Entity* GetLocalPlayer() const { return m_entities.Find( m_player ); }

        virtual void OnStart() = 0;

        // Sample the controls. Buttons are the ones held or pressed this frame
        virtual PlayerInput OnInput() = 0;

        // Entities are already interpolated at this point
        virtual void OnUpdate( float dt ) = 0;

    private:
        Entity& ReplicateEntity( const EntityState& state );
        void ReplicateComponents( Entity& entity, const EntityState& state );

    private:
        Scene m_scene;
        SceneRenderer m_sceneRenderer;

        ReplicatedEntities m_entities;
        std::unordered_map<std::string, std::function<Entity&( Scene& )>> m_classes;
        std::unordered_map<std::string, std::function<void( Entity& )>> m_componentClasses;
        EntityId m_player; // server id

        PlayerInput m_input;
        std::uint32_t m_pressedButtons = 0; // accumulated since the last tick
    };
}
