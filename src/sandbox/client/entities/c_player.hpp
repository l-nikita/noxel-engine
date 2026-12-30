#pragma once

#include "game/shared/entity.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class C_Player final : public game::Entity
    {
    protected:
        void OnSpawn() override;
    };
}
