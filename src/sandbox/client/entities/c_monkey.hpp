#pragma once

#include "game/shared/entity.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class C_Monkey final : public game::Entity
    {
    public:
        void OnSpawn() override;
    };
}
