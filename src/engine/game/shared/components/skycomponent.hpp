#pragma once

#include <string>
#include <utility>

#include "game/shared/component.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    // Purpose: Sky of the scene, also lights everything a bit. Black without it
    // NOTE: Only the first enabled one is used
    //-----------------------------------------------------------------------------
    class SkyComponent final : public Component
    {
    public:
        static void Reflect( refl::Builder<SkyComponent>& type )
        {
            type.Field<&SkyComponent::m_Material>( refl::NET | refl::SAVE );
        }

        SkyComponent() = default;

        explicit SkyComponent( std::string material )
            : m_Material( std::move( material ) )
        {
        }

        std::string m_Material; // e.g. materials/skybox.nmt
    };
}
