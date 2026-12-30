#pragma once

#include "game/shared/entity.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    // Purpose: Moved by the server, we only swap the material when it opens
    //-----------------------------------------------------------------------------
    class C_Door final : public game::Entity
    {
    public:
        static void Reflect( refl::Builder<C_Door>& type ) { type.Field<&C_Door::m_open>( refl::NET ); }

        void OnSpawn() override;
        void OnDataChanged() override;

    private:
        bool m_open = false;
    };
}
