#pragma once

#include <string>
#include <utility>

#include "game/shared/component.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class ModelComponent : public Component
    {
    public:
        static void Reflect( refl::Builder<ModelComponent>& type )
        {
            type.Field<&ModelComponent::m_Model>( refl::NET | refl::SAVE );
            type.Field<&ModelComponent::m_Material>( refl::NET | refl::SAVE );
            type.Field<&ModelComponent::m_Visible>( refl::NET | refl::SAVE );
        }

        ModelComponent() = default;

        explicit ModelComponent( std::string model, std::string material = {} )
            : m_Model( std::move( model ) ), m_Material( std::move( material ) )
        {
        }

        std::string m_Model;
        std::string m_Material;
        bool m_Visible = true;
    };
}
