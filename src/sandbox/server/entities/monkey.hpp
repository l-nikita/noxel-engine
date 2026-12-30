#pragma once

#include "game/shared/entity.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    // Purpose: Flies in circles and pushes everything in its way
    //-----------------------------------------------------------------------------
    class Monkey final : public game::Entity
    {
    public:
        static void Reflect( refl::Builder<Monkey>& type ) { type.Networked(); }

    protected:
        void OnSpawn() override;
        void OnFixedUpdate( float dt ) override;

    private:
        game::EntityId m_spotlight;

        float m_time = 0.0f;
    };
}
