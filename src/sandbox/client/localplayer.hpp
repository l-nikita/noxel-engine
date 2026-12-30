#pragma once

#include <glm/glm.hpp>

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
    // Purpose: Controls and camera of the local player
    //-----------------------------------------------------------------------------
    class LocalPlayer final
    {
    public:
        LocalPlayer( render::Camera& camera, phys::IPhysicsWorld& physics, game::LightComponent& flashlight );

        game::PlayerInput HandleInput();

        void UpdateCamera( const glm::vec3& feetPos );

        bool IsFirstPerson() const noexcept { return m_curCameraMode == FIRST_PERSON; }

    private:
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

        render::Camera& m_camera;
        phys::IPhysicsWorld& m_physics;
        game::LightComponent& m_flashlight;

        CameraMode m_curCameraMode = FIRST_PERSON;
        glm::vec3 m_freeCameraPosition = glm::vec3( 0.0f );

        float m_yaw = 0.0f;
        float m_pitch = 0.0f;
    };
}
