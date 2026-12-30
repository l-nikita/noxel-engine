#pragma once

#include "game/shared/components/lightcomponent.hpp"

namespace render::lighting
{
    class Light;
}

namespace game
{
    //-----------------------------------------------------------------------------
    // Purpose: Shows LightComponent. Just change the fields, the scene renderer picks
    //          them up every frame
    //-----------------------------------------------------------------------------
    class C_LightComponent final : public LightComponent
    {
    public:
        static void Reflect( refl::Builder<C_LightComponent>& type ) { type.Base<LightComponent>(); }

        void UpdateLight();
        void OnDestroy() override;

    private:
        render::lighting::Light* m_light = nullptr;
    };
}
