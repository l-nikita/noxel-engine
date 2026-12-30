#include "client/localplayer.hpp"

#include <algorithm>

#include "engine.hpp"
#include "window.hpp"
#include "game/shared/components/lightcomponent.hpp"
#include "input/iinput.hpp"
#include "physics/iphysicsworld.hpp"
#include "renderer/camera.hpp"
#include "shared/buttons.hpp"
#include "shared/character.hpp"

namespace sandbox
{
    constexpr auto SENSITIVITY = 0.15f;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    LocalPlayer::LocalPlayer( render::Camera& camera, phys::IPhysicsWorld& physics,
                              game::LightComponent& flashlight )
        : m_camera( camera ), m_physics( physics ), m_flashlight( flashlight )
    {
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    bool LocalPlayer::CanControl()
    {
        return g_Input->GetRelativeMouseMode() && g_Engine->GetPrimaryWindow()->IsInputFocused();
    }

    glm::vec2 LocalPlayer::GetMoveKeys()
    {
        auto move = glm::vec2( 0.0f );

        if ( g_Input->IsKeyDown( SDL_SCANCODE_W ) )
            move.y += 1.0f;
        if ( g_Input->IsKeyDown( SDL_SCANCODE_S ) )
            move.y -= 1.0f;
        if ( g_Input->IsKeyDown( SDL_SCANCODE_A ) )
            move.x -= 1.0f;
        if ( g_Input->IsKeyDown( SDL_SCANCODE_D ) )
            move.x += 1.0f;

        return move;
    }

    //-----------------------------------------------------------------------------
    game::PlayerInput LocalPlayer::HandleInput()
    {
        const auto delta = g_Input->GetMouseDelta();

        if ( !CanControl() )
            return {.Yaw = m_yaw, .Pitch = m_pitch};

        m_yaw += delta.x * SENSITIVITY;
        m_pitch += delta.y * SENSITIVITY;
        m_pitch = std::clamp( m_pitch, -85.0f, 85.0f );

        const auto qPitch = glm::angleAxis( glm::radians( m_pitch ), glm::vec3( 1, 0, 0 ) );
        const auto qYaw = glm::angleAxis( glm::radians( m_yaw ), glm::vec3( 0, 1, 0 ) );
        m_camera.SetRotation( qYaw * qPitch );

        if ( g_Input->IsKeyPressed( SDL_SCANCODE_C ) && m_curCameraMode != FREE_CAM )
        {
            m_curCameraMode = m_curCameraMode == FIRST_PERSON ? THIRD_PERSON : FIRST_PERSON;
        } else if ( g_Input->IsKeyPressed( SDL_SCANCODE_V ) && m_curCameraMode != THIRD_PERSON )
        {
            if ( m_curCameraMode == FIRST_PERSON )
            {
                m_curCameraMode = FREE_CAM;
                m_freeCameraPosition = m_camera.GetPosition() + m_camera.Backward() * 3.0f;
            } else
                m_curCameraMode = FIRST_PERSON;
        }

        if ( g_Input->IsKeyPressed( SDL_SCANCODE_F ) )
            m_flashlight.m_On = !m_flashlight.m_On;

        game::PlayerInput input{.Yaw = m_yaw, .Pitch = m_pitch};

        if ( m_curCameraMode != FREE_CAM )
            input.Move = GetMoveKeys();

        if ( g_Input->IsKeyDown( SDL_SCANCODE_SPACE ) || g_Input->IsKeyPressed( SDL_SCANCODE_SPACE ) )
            input.Buttons |= BUTTON_JUMP;
        if ( g_Input->IsKeyDown( SDL_SCANCODE_E ) || g_Input->IsKeyPressed( SDL_SCANCODE_E ) )
            input.Buttons |= BUTTON_USE;

        return input;
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void LocalPlayer::UpdateCamera( const glm::vec3& feetPos )
    {
        auto eyePos = feetPos + glm::vec3( 0, CHARACTER_EYE_HEIGHT, 0 );

        if ( m_curCameraMode == FREE_CAM )
        {
            const auto move = GetMoveKeys();
            const auto speed = g_Input->IsKeyDown( SDL_SCANCODE_LSHIFT ) ? 10.0f : 3.0f;

            m_freeCameraPosition += ( m_camera.Forward() * move.y + m_camera.Right() * move.x )
                    * g_Engine->DeltaTime() * speed;
            eyePos = m_freeCameraPosition;
        }

        if ( m_curCameraMode == THIRD_PERSON )
        {
            // NOTE: Client physics only has the level, so the camera goes through moving objects
            const auto target = eyePos + m_camera.Backward() * 3.0f;
            const auto hit = m_physics.Raycast( eyePos, target );
            eyePos = hit ? hit->Position : target;
        }

        m_camera.SetPosition( eyePos );
    }
}
