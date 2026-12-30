#pragma once

#include <cstdint>
#include <memory>

#include <glm/glm.hpp>

#include "game/shared/entity.hpp"
#include "game/shared/protocol.hpp"
#include "physics/icharacter.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class Player final : public game::Entity
    {
    public:
        static void Reflect( refl::Builder<Player>& type ) { type.Networked(); }

        void SetInput( const game::PlayerInput& input );

    protected:
        void OnSpawn() override;
        void OnFixedUpdate( float dt ) override;

    private:
        void UpdateMovement( float dt );
        void Use( float yaw, float pitch );

    private:
        std::unique_ptr<phys::ICharacter> m_character;

        float m_jumpBufferRemaining = 0.0f;
        float m_coyoteTimeRemaining = 0.0f;

        glm::vec3 m_moveInput = {};
        std::uint32_t m_buttons = 0;
    };
}
