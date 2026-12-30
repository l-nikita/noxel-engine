#pragma once

namespace game
{
    //-----------------------------------------------------------------------------

    class Entity;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class Component
    {
        friend class Entity; // ❤️

    public:
        virtual ~Component() = default;

        Entity& GetOwner() const noexcept { return *m_owner; }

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

    private:
        Entity* m_owner = nullptr;
        bool m_enabled = true;
    };
}
