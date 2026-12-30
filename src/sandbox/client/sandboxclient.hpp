#pragma once

#include <memory>

#include <glm/gtc/quaternion.hpp>

#include "client/localplayer.hpp"
#include "game/client/client.hpp"
#include "shared/level.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class SandboxClient final : public game::Client
    {
    protected:
        void OnStart() override;
        game::PlayerInput OnInput() override;
        void OnUpdate( float dt ) override;

    private:
        void SetupLevel();
        void SetupLights();

    private:
        Level m_level;

        render::lighting::Light* m_light1 = nullptr;
        render::lighting::Light* m_light2 = nullptr;
        render::lighting::Light* m_light4 = nullptr;
        render::lighting::Light* m_flashlight = nullptr;

        glm::quat m_flashlightRot = glm::quat();

        std::unique_ptr<LocalPlayer> m_localPlayer;
    };
}
