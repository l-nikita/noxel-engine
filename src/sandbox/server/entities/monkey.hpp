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

        void OnSpawn() override;
        void OnFixedUpdate( float dt ) override;

    private:
        float m_time = 0.0f;
    };
}
