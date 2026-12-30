#pragma once

#include "reflection/reflection.hpp"

namespace game
{
    //-----------------------------------------------------------------------------

    class Entity;
    class Scene;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class Component
    {
        friend class Entity; // ❤️

    public:
        virtual ~Component() = default;

        // Redeclare this in your class to describe its fields
        static void Reflect( auto& )
        {
        }

        const refl::Type& GetType() const noexcept { return m_type; }

        Entity& GetOwner() const noexcept;
        Scene& GetScene() const noexcept;

        bool IsEnabled() const noexcept { return m_enabled; }
        void SetEnabled( bool enabled ) { m_enabled = enabled; }

        virtual void OnAttach()
        {
        }

        virtual void OnSpawn()
        {
        }

        virtual void OnUpdate( float dt )
        {
        }

        virtual void OnFixedUpdate( float dt )
        {
        }

        virtual void OnDestroy()
        {
        }

        // Client only
        virtual void OnDataChanged()
        {
        }

    private:
        refl::Type m_type;
        Entity* m_owner = nullptr;
        bool m_enabled = true;
    };
}
