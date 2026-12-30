#pragma once

#include "game/client/components/c_lightcomponent.hpp"
#include "game/shared/entity.hpp"
#include "game/shared/protocol.hpp"

namespace phys
{
    class IPhysicsWorld;
}

namespace render
{
    class Camera;
}

namespace game
{
    class LightComponent;
}


namespace sandbox
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class C_Player final : public game::Entity
    {
    public:
        game::PlayerInput HandleInput();
        bool IsFirstPerson() const noexcept { return m_curCameraMode == FIRST_PERSON; }

    protected:
        void OnSpawn() override;

        void OnUpdate( float dt ) override;

    private:
        void UpdateCamera();

        static bool CanControl();

        // x = right, y = forward
        static glm::vec2 GetMoveKeys();

    private:
        enum CameraMode
        {
            FIRST_PERSON,
            THIRD_PERSON,
            FREE_CAM,
        };

        render::Camera* m_camera = nullptr;

        game::C_LightComponent* m_flashlight = nullptr;
        glm::quat m_flashlightRot = glm::quat();

        CameraMode m_curCameraMode = FIRST_PERSON;
        glm::vec3 m_freeCameraPosition = glm::vec3( 0.0f );

        float m_yaw = 0.0f;
        float m_pitch = 0.0f;
    };
}
