#include "client/sandboxclient.hpp"

#include "client/entities/c_door.hpp"
#include "client/entities/c_monkey.hpp"
#include "client/entities/c_player.hpp"
#include "engine/iengine.hpp"
#include "game/client/components/modelcomponent.hpp"
#include "physics/iphysicsworld.hpp"
#include "renderer/camera.hpp"
#include "renderer/irenderpipeline.hpp"
#include "renderer/lighting.hpp"
#include "renderer/resourcemanager.hpp"

namespace sandbox
{
    //-----------------------------------------------------------------------------
    // Server classes, we only need their names

    class Player;
    class Monkey;
    class Door;

    //-----------------------------------------------------------------------------

    using namespace render;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void SandboxClient::OnStart()
    {
        RegisterEntity<Player, C_Player>();
        RegisterEntity<Monkey, C_Monkey>();
        RegisterEntity<Door, C_Door>();

        SetupLevel();
        SetupLights();

        m_localPlayer = std::make_unique<LocalPlayer>( *g_RenderPipeline->GetCamera(), GetScene().GetPhysics(),
                                                       *m_flashlight );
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

            auto& flags = player->GetComponent<game::ModelComponent>()->m_Flags;
            if ( m_localPlayer->IsFirstPerson() )
                flags |= Flags::NO_DRAW;
            else
                flags &= ~Flags::NO_DRAW;
        }

        for ( const auto& entity: GetScene().GetEntities() )
        {
            if ( const auto* monkey = dynamic_cast<const C_Monkey*>(entity.get()) )
                m_light2->LookAt( monkey->GetPosition() );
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
        m_level.Load( GetScene() );

        auto& teapot = GetScene().CreateEntity<game::Entity>();
        teapot.SetPosition( {-10.0f, -2.0f, 5.0f} ).SetScale( 0.5f );
        teapot.AddComponent<game::ModelComponent>( "models/utah_teapot.nmdl" );
        teapot.Spawn();

        GetScene().GetPhysics().OptimizeBroadPhase();
    }

    //-----------------------------------------------------------------------------
    void SandboxClient::SetupLights()
    {
        const auto lights = g_RenderPipeline->GetLightManager();

        m_light1 = lights->CreateLight( lighting::LIGHT_POINT ).Light.get();
        m_light1->SetColor( glm::vec3( 1.0f, 0.0f, 0.0f ) )
                .SetRadius( 3.0f );

        m_light2 = lights->CreateLight( lighting::LIGHT_SPOT, true ).Light.get();
        m_light2->SetColor( glm::vec3( 1.0f, 1.0f, 1.0f ) )
                .SetBrightness( 2.0f )
                .SetPosition( glm::vec3( 0.0f, -3.0f, 11.0f ) )
                .SetRadius( 45.0f )
                .SetOuterCutoff( 70.0f );

        lights->CreateLight( lighting::LIGHT_POINT ).Light
                ->SetColor( glm::vec3( 0.0f, 0.0f, 1.0f ) )
                .SetPosition( glm::vec3( 0.0f, -1.0f, 0.0f ) )
                .SetRadius( 5.0f );

        m_light4 = lights->CreateLight( lighting::LIGHT_SPOT, true ).Light.get();
        m_light4->SetColor( glm::vec3( 0.0f, 1.0f, 0.0f ) )
                .SetBrightness( 15.0f )
                .SetRadius( 20.0f )
                .SetInnerCutoff( 0.0f )
                .SetOuterCutoff( 60.0f );

        /*
        const glm::vec3 sunDirection = glm::normalize( glm::vec3( -0.35f, -1.0f, 0.25f ) );

        lights->CreateLight( lighting::LIGHT_DIRECTIONAL, true ).Light
                ->SetColor( glm::vec3( 0.25f, 0.23f, 0.19f ) )
                .SetRotation( glm::rotation( glm::vec3( 0.0f, 0.0f, 1.0f ), sunDirection ) )
                .SetPosition( glm::vec3( 0.0f, -3.0f, 0.0f ) - sunDirection * 35.0f )
                .SetRadius( 60.0f );
        */

        m_flashlight = lights->CreateLight( lighting::LIGHT_SPOT, true ).Light.get();
        m_flashlight->SetColor( glm::vec3( 1.0f, 1.0f, 1.0f ) )
                .SetBrightness( 1.5f )
                .SetRadius( 100.0f )
                .SetOuterCutoff( 75.0f )
                .SetInnerCutoff( 60.0f );
    }
}
