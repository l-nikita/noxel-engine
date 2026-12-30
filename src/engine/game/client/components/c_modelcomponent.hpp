#pragma once

#include <memory>
#include <string_view>
#include <vector>

#include "game/shared/components/modelcomponent.hpp"
#include "renderer/flags.hpp"
#include "renderer/model.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    // Purpose: Loads and shows what ModelComponent describes. Can also be used without
    //          a server one, for things that only exist on the client
    //-----------------------------------------------------------------------------
    class C_ModelComponent final : public ModelComponent
    {
    public:
        static void Reflect( refl::Builder<C_ModelComponent>& type ) { type.Base<ModelComponent>(); }

        render::Flags m_Flags = render::Flags::NONE;

        C_ModelComponent() = default;
        explicit C_ModelComponent( std::shared_ptr<render::Model> model );
        explicit C_ModelComponent( const fs::Path& modelPath );

        // Resets materials to the ones of the model
        void SetModel( std::shared_ptr<render::Model> model );

        void SetMaterial( const std::shared_ptr<render::Material>& material );
        void SetMaterial( std::string_view slot, const std::shared_ptr<render::Material>& material );

        // NULL until the server tells us the model
        const render::Model* GetModel() const;
        const render::Material& GetMaterial( std::size_t part ) const;

        void OnDataChanged() override;

    private:
        std::shared_ptr<render::Model> m_model;
        std::vector<std::shared_ptr<render::Material>> m_materials;
    };
}
