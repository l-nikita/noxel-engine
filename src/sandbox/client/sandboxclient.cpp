#include "client/sandboxclient.hpp"
#include "client/entities/c_player.hpp"
#include "engine/iengine.hpp"
#include "game/client/components/c_lightcomponent.hpp"
#include "game/client/components/c_modelcomponent.hpp"
#include "physics/iphysicsworld.hpp"
#include "renderer/camera.hpp"
#include "renderer/irenderpipeline.hpp"
#include "renderer/resourcemanager.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    // Server classes, we only need their names

    class Player;
    class Door;

    //-----------------------------------------------------------------------------

    using namespace render;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void SandboxClient::OnStart()
    {
        RegisterEntity<Player, C_Player>();

        SetupLevel();
        SetupLights();

        m_localPlayer = std::make_unique<LocalPlayer>( *g_RenderPipeline->GetCamera(), GetScene().GetPhysics(),
                                                       *m_flashlight->GetComponent<game::LightComponent>() );
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    game::PlayerInput SandboxClient::OnInput()
    {
        return m_localPlayer->HandleInput();
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void SandboxClient::OnUpdate( const float dt )
    {
        if ( auto* player = GetPlayer() )
        {
            const auto feetPos = player->GetPosition();
            m_localPlayer->UpdateCamera( feetPos );

            // Cube origin is in the center, not at the feet
            player->SetPosition( feetPos + TRANSFORM_UP );

            auto& flags = player->GetComponent<game::C_ModelComponent>()->m_Flags;
            if ( m_localPlayer->IsFirstPerson() )
                flags |= Flags::NO_DRAW;
            else
                flags &= ~Flags::NO_DRAW;
        }

        const auto time = g_Engine->ElapsedTime();
        m_light1->SetPosition( glm::vec3( sin( time ) * 5.0f, -3.0f, cos( time ) * 5.0f ) );

        const auto pivot = glm::vec3( -10.0f, -2.0f, 5.0f );
        m_light4->RotateAround( pivot, time * 40.0f, glm::vec3( 4.0f, 3.0f, 0.0f ), glm::vec3( 0.0f, 1.0f, 0.0f ) );
        m_light4->LookAt( pivot );

        const auto camera = g_RenderPipeline->GetCamera();
        const float t = glm::clamp( 1.0f - glm::exp( -12.0f * dt ), 0.0f, 1.0f );
        m_flashlightRot = glm::slerp( m_flashlightRot, camera->GetRotation(), t );

        m_flashlight->SetPosition( camera->GetPosition() + camera->Right() * 0.5f );
        m_flashlight->SetRotation( m_flashlightRot );
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void SandboxClient::SetupLevel()
    {
        m_level.Load( GetScene(), []( game::Entity& entity, const Level::LevelBox& box )
        {
            assets::ModelData data;
            data.Meshes.push_back( MeshBuilder::Get().CreateCube( box.UvScale ) );

            entity.AddComponent<game::C_ModelComponent>( std::make_shared<Model>( data ) )
                    .SetMaterial( g_Resources->GetMaterial( box.Material ) );
        } );

        auto& teapot = GetScene().CreateEntity<game::Entity>();
        teapot.SetPosition( {-10.0f, -2.0f, 5.0f} ).SetScale( 0.5f );
        teapot.AddComponent<game::C_ModelComponent>( "models/utah_teapot.nmdl" );
        teapot.Spawn();

        GetScene().GetPhysics().OptimizeBroadPhase();
    }

    //-----------------------------------------------------------------------------
    void SandboxClient::SetupLights()
    {
        const auto create = [this]( const glm::vec3& position, const glm::vec3& color, const float radius )
            -> game::C_LightComponent&
        {
            auto& entity = GetScene().CreateEntity<game::Entity>();
            entity.SetPosition( position );
            entity.Spawn();

            auto& light = entity.AddComponent<game::C_LightComponent>();
            light.m_Color = color;
            light.m_Radius = radius;
            return light;
        };

        m_light1 = &create( {}, {1.0f, 0.0f, 0.0f}, 3.0f ).GetOwner();

        create( {0.0f, -1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, 5.0f );

        auto& light4 = create( {}, {0.0f, 1.0f, 0.0f}, 20.0f );
        light4.m_Type = lighting::LIGHT_SPOT;
        light4.m_Shadows = true;
        light4.m_Brightness = 15.0f;
        light4.m_OuterAngle = 60.0f;
        light4.m_InnerAngle = 0.0f;
        m_light4 = &light4.GetOwner();

        /*
        const glm::vec3 sunDirection = glm::normalize( glm::vec3( -0.35f, -1.0f, 0.25f ) );

        auto& sun = create( glm::vec3( 0.0f, -3.0f, 0.0f ) - sunDirection * 35.0f, {0.25f, 0.23f, 0.19f}, 60.0f );
        sun.m_Type = lighting::LIGHT_DIRECTIONAL;
        sun.m_Shadows = true;
        sun.GetOwner().SetRotation( glm::rotation( glm::vec3( 0.0f, 0.0f, 1.0f ), sunDirection ) );
        */

        auto& flashlight = create( {}, {1.0f, 1.0f, 1.0f}, 100.0f );
        flashlight.m_Type = lighting::LIGHT_SPOT;
        flashlight.m_Shadows = true;
        flashlight.m_Brightness = 1.5f;
        flashlight.m_OuterAngle = 75.0f;
        flashlight.m_InnerAngle = 60.0f;
        m_flashlight = &flashlight.GetOwner();
    }
}
