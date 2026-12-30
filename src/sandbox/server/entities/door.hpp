#pragma once

#include "game/shared/entity.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    // Purpose: Sliding door, toggled by the player
    //-----------------------------------------------------------------------------
    class Door final : public game::Entity
    {
    public:
        static void Reflect( refl::Builder<Door>& type ) { type.Field<&Door::m_open>( refl::NET | refl::SAVE ); }

        void Use() { m_open = !m_open; }

    protected:
        void OnSpawn() override;
        void OnFixedUpdate( float dt ) override;

    private:
        bool m_open = false;

        float m_offset = 0.0f;
        glm::vec3 m_startPos = {};
    };
}
