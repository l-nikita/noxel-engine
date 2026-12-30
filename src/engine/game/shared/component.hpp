#pragma once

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

    private:
        Entity* m_owner = nullptr;
        bool m_enabled = true;
    };
}
