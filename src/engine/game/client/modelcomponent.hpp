#pragma once

#include <memory>
#include <string_view>
#include <vector>

#include "game/shared/component.hpp"
#include "renderer/flags.hpp"
#include "renderer/model.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class ModelComponent final : public Component
    {
    public:
        render::Flags m_Flags = render::Flags::NONE;

        explicit ModelComponent( std::shared_ptr<render::Model> model );
        explicit ModelComponent( const fs::Path& modelPath );

        void SetMaterial( const std::shared_ptr<render::Material>& material );
        void SetMaterial( std::string_view slot, const std::shared_ptr<render::Material>& material );

        const render::Model& GetModel() const;
        const render::Material& GetMaterial( std::size_t part ) const;

    private:
        std::shared_ptr<render::Model> m_model;
        std::vector<std::shared_ptr<render::Material>> m_materials;
    };
}
