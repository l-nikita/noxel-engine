#pragma once

#include "game/shared/entity.hpp"

namespace game
{
    class LightComponent;
    class ModelComponent;
}

namespace sandbox
{
    //-----------------------------------------------------------------------------
    // Purpose: Shows that the server can change lights and materials
    //-----------------------------------------------------------------------------
    class Lamp final : public game::Entity
    {
    public:
        static void Reflect( refl::Builder<Lamp>& type ) { type.Networked(); }

    protected:
        void OnSpawn() override;
        void OnFixedUpdate( float dt ) override;

    private:
        game::LightComponent* m_light = nullptr;
        game::ModelComponent* m_model = nullptr;

        float m_time = 0.0f;
    };
}
