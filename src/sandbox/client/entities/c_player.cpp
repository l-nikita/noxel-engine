#include "client/entities/c_player.hpp"
#include "engine/iengine.hpp"
#include "game/client/components/c_lightcomponent.hpp"
#include "game/client/components/c_modelcomponent.hpp"
#include "game/shared/scene.hpp"
#include "game/shared/components/lightcomponent.hpp"
#include "input/iinput.hpp"
#include "physics/iphysicsworld.hpp"
#include "renderer/camera.hpp"
#include "renderer/irenderpipeline.hpp"
#include "renderer/resourcemanager.hpp"
#include "shared/buttons.hpp"
#include "shared/character.hpp"
#include "shared/level.hpp"

namespace sandbox
{
    constexpr auto SENSITIVITY = 0.15f;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void C_Player::OnSpawn()
    {
        auto data = MeshBuilder::Get().CreateCubeModel();
        for ( auto& mesh: data.Meshes )
        {
            for ( auto& vertex: mesh.Vertices )
                vertex.Position.y += 1.0f;
        }

        AddComponent<game::C_ModelComponent>( std::make_shared<render::Model>( data ) ).SetMaterial(
            g_Resources->GetMaterial( LEVEL_METAL ) );

        auto& lightEnt = GetScene().CreateEntity<Entity>();
        lightEnt.SetPosition( {GetPosition()} );
        lightEnt.Spawn();

        auto& flashlight = lightEnt.AddComponent<game::C_LightComponent>();
        flashlight.m_Color = {1.0f, 1.0f, 1.0f};
        flashlight.m_Radius = 100.0f;
        flashlight.m_Type = render::lighting::LIGHT_SPOT;
        flashlight.m_Shadows = true;
        flashlight.m_Brightness = 1.5f;
        flashlight.m_OuterAngle = 75.0f;
        flashlight.m_InnerAngle = 60.0f;
        m_flashlight = &flashlight;

        m_camera = g_RenderPipeline->GetCamera();
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    bool C_Player::CanControl()
    {
        return g_Input->GetRelativeMouseMode() && g_Engine->GetPrimaryWindow()->IsInputFocused();
    }

    glm::vec2 C_Player::GetMoveKeys()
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
    game::PlayerInput C_Player::HandleInput()
    {
        const auto delta = g_Input->GetMouseDelta();

        if ( !CanControl() )
            return {.Yaw = m_yaw, .Pitch = m_pitch};

        m_yaw += delta.x * SENSITIVITY;
        m_pitch += delta.y * SENSITIVITY;
        m_pitch = std::clamp( m_pitch, -85.0f, 85.0f );

        const auto qPitch = glm::angleAxis( glm::radians( m_pitch ), glm::vec3( 1, 0, 0 ) );
        const auto qYaw = glm::angleAxis( glm::radians( m_yaw ), glm::vec3( 0, 1, 0 ) );
        m_camera->SetRotation( qYaw * qPitch );

        if ( g_Input->IsKeyPressed( SDL_SCANCODE_C ) && m_curCameraMode != FREE_CAM )
        {
            m_curCameraMode = m_curCameraMode == FIRST_PERSON ? THIRD_PERSON : FIRST_PERSON;
        } else if ( g_Input->IsKeyPressed( SDL_SCANCODE_V ) && m_curCameraMode != THIRD_PERSON )
        {
            if ( m_curCameraMode == FIRST_PERSON )
            {
                m_curCameraMode = FREE_CAM;
                m_freeCameraPosition = m_camera->GetPosition() + m_camera->Backward() * 3.0f;
            } else
                m_curCameraMode = FIRST_PERSON;
        }

        if ( g_Input->IsKeyPressed( SDL_SCANCODE_F ) )
            m_flashlight->m_On = !m_flashlight->m_On;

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
    void C_Player::OnUpdate( float dt )
    {
        UpdateCamera();

        const float t = glm::clamp( 1.0f - glm::exp( -12.0f * dt ), 0.0f, 1.0f );
        m_flashlightRot = glm::slerp( m_flashlightRot, m_camera->GetRotation(), t );

        auto& lightEnt = m_flashlight->GetOwner();
        lightEnt.SetPosition( m_camera->GetPosition() + m_camera->Right() * 0.5f );
        lightEnt.SetRotation( m_flashlightRot );

        auto& flags = GetComponent<game::C_ModelComponent>()->m_Flags;
        if ( IsFirstPerson() )
            flags |= render::Flags::NO_DRAW;
        else
            flags &= ~render::Flags::NO_DRAW;
    }

    void C_Player::UpdateCamera()
    {
        auto eyePos = GetPosition() + glm::vec3( 0, CHARACTER_EYE_HEIGHT, 0 );

        if ( m_curCameraMode == FREE_CAM )
        {
            const auto move = GetMoveKeys();
            const auto speed = g_Input->IsKeyDown( SDL_SCANCODE_LSHIFT ) ? 10.0f : 3.0f;

            m_freeCameraPosition += ( m_camera->Forward() * move.y + m_camera->Right() * move.x )
                    * g_Engine->DeltaTime() * speed;
            eyePos = m_freeCameraPosition;
        }

        if ( m_curCameraMode == THIRD_PERSON )
        {
            const auto target = eyePos + m_camera->Backward() * 3.0f;
            const auto hit = GetScene().GetPhysics().Raycast( eyePos, target );
            eyePos = hit ? hit->Position : target;
        }

        m_camera->SetPosition( eyePos );
    }
}
