#include "sandbox.hpp"

#include <glm/gtx/quaternion.hpp>

#include "assetsystem/modeldata.hpp"
#include "assetsystem/utils/meshbuilder.hpp"
#include "engine/iengine.hpp"
#include "game/client/modelcomponent.hpp"
#include "physics/physicsworld.hpp"
#include "renderer/camera.hpp"
#include "renderer/irenderpipeline.hpp"
#include "renderer/lighting.hpp"
#include "renderer/resourcemanager.hpp"

using namespace render;

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
static glm::vec3 GetOrbitPosition( const float time )
{
    return {sin( time ), -3.0f, cos( time )};
}

static glm::quat GetOrbitRotation( const float time )
{
    return glm::angleAxis( time * 3.0f, glm::vec3( 0.0f, 1.0f, 0.0f ) );
}

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
void Sandbox::Initialize()
{
    m_scene = std::make_unique<game::Scene>();

    SetupBodies();
    SetupModels();
    SetupLights();
    SetupPlayer();
}

void Sandbox::Shutdown()
{
    m_player.reset();
    m_scene.reset();
}

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
void Sandbox::HandleInput()
{
    m_player->HandleInput();
}

void Sandbox::FixedUpdate( const float dt )
{
    m_player->FixedUpdate( dt );

    const auto time = g_Engine->ElapsedTime();
    m_scene->GetPhysics().GetSystem()->GetBodyInterface().SetPositionAndRotation(
        m_orbitBody,
        utils::JPH_Vec3_GLM( GetOrbitPosition( time ) ),
        utils::JPH_Quat_GLM( GetOrbitRotation( time ) ),
        JPH::EActivation::Activate );

    m_scene->FixedUpdate( dt );
}

void Sandbox::Update( const float dt )
{
    m_scene->Update( dt );

    m_player->Update();
    m_player->Draw();

    const auto time = g_Engine->ElapsedTime();

    if ( auto* orbit = m_scene->GetEntity( m_orbit ) )
    {
        orbit->SetPosition( GetOrbitPosition( time ) );
        orbit->SetRotation( GetOrbitRotation( time ) );
    }

    m_light1->SetPosition( glm::vec3( sin( time ) * 5.0f, -3.0f, cos( time ) * 5.0f ) );
    m_light2->LookAt( GetOrbitPosition( time ) );

    const auto pivot = glm::vec3( -10.0f, -2.0f, 5.0f );
    m_light4->RotateAround( pivot, time * 40.0f, glm::vec3( 4.0f, 3.0f, 0.0f ), glm::vec3( 0.0f, 1.0f, 0.0f ) );
    m_light4->LookAt( pivot );

    const auto camera = g_RenderPipeline->GetCamera();
    const float t = glm::clamp( 1.0f - glm::exp( -12.0f * dt ), 0.0f, 1.0f );
    m_flashlightRot = glm::slerp( m_flashlightRot, camera->GetRotation(), t );

    m_flashlight->SetPosition( camera->GetPosition() + camera->Right() * 0.5f );
    m_flashlight->SetRotation( m_flashlightRot );
}

void Sandbox::Render()
{
    m_sceneRenderer.Render( *m_scene );
}

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
void Sandbox::SetupBodies()
{
    auto& physics = m_scene->GetPhysics();

    const auto createBox = [&physics]( const JPH::RVec3& pos, const JPH::Vec3& halfExtent, const JPH::ObjectLayer layer )
    {
        return physics.CreateShapeBox(
            pos, JPH::Quat::sIdentity(),
            JPH::RVec3::sZero(), JPH::Quat::sIdentity(),
            new JPH::BoxShapeSettings( halfExtent ),
            JPH::EActivation::Activate, JPH::EMotionType::Static, layer );
    };

    using namespace phys::Layers;

    createBox( {0.0f, -5.0f, 0.0f}, {20.0f, 1.0f, 20.0f}, MOVING ); // floor
    createBox( {5.0f, -3.0f, 10.0f}, {3.0f, 1.0f, 3.0f}, NON_MOVING ); // platform

    createBox( {0.0f, -3.0f, -5.0f}, {1.0f, 1.0f, 1.0f}, NON_MOVING );
    createBox( {0.0f, -3.0f, 15.0f}, {1.0f, 1.0f, 1.0f}, NON_MOVING );
    createBox( {-5.0f, -3.0f, -2.0f}, {1.0f, 1.0f, 1.0f}, NON_MOVING );

    m_orbitBody = createBox( {0.0f, 0.0f, 0.0f}, {0.5f, 0.5f, 0.5f}, MOVING );

    physics.GetSystem()->OptimizeBroadPhase();
}

//-----------------------------------------------------------------------------
void Sandbox::SetupModels()
{
    const auto createCube = []( const float uvScale = 1.0f )
    {
        assets::ModelData data;
        data.Meshes.push_back( MeshBuilder::Get().CreateCube( uvScale ) );
        return std::make_shared<Model>( data );
    };

    m_cube = createCube();
    m_metal = g_Resources->GetMaterial( "materials/metal/diamond_plate_007d/diamond_plate_007d.nmt" );

    const auto ground = g_Resources->GetMaterial( "materials/ground/ground_048/ground_048.nmt" );
    const auto tile = g_Resources->GetMaterial( "materials/tile/tiles_012/tiles_012.nmt" );

    //-----------------------------------------------------------------------------
    const auto addModel = [this]( const std::shared_ptr<Model>& model, const glm::vec3& pos,
                                  const glm::vec3& scale = glm::vec3( 1.0f ) ) -> game::ModelComponent&
    {
        auto& entity = m_scene->CreateEntity<game::Entity>();
        entity.SetPosition( pos );
        entity.SetScale( scale );

        auto& component = entity.AddComponent<game::ModelComponent>( model );
        entity.Spawn();
        return component;
    };

    addModel( g_Resources->GetModel( "models/utah_teapot.nmdl" ), {-10.0f, -2.0f, 5.0f}, glm::vec3( 0.5f ) );

    addModel( m_cube, {0.0f, -3.0f, -5.0f} ).SetMaterial( m_metal );
    addModel( m_cube, {0.0f, -3.0f, 15.0f} ).SetMaterial( ground );
    addModel( m_cube, {-5.0f, -3.0f, -2.0f} ).SetMaterial( m_metal );
    addModel( m_cube, {5.0f, -3.0f, 10.0f}, {3.0f, 1.0f, 3.0f} ).SetMaterial( m_metal );
    addModel( createCube( 8.0f ), {0.0f, -5.0f, 0.0f}, {20.0f, 1.0f, 20.0f} ).SetMaterial( tile );

    m_orbit = addModel( g_Resources->GetModel( "models/monkey_smooth.nmdl" ), {}, glm::vec3( 0.5f ) )
            .GetOwner().GetId();
}

//-----------------------------------------------------------------------------
void Sandbox::SetupLights()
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

//-----------------------------------------------------------------------------
void Sandbox::SetupPlayer()
{
    auto& entity = m_scene->CreateEntity<game::Entity>();
    entity.SetScale( glm::vec3( 0.3f, 1.0f, 0.3f ) );

    auto& model = entity.AddComponent<game::ModelComponent>( m_cube );
    model.SetMaterial( m_metal );
    entity.Spawn();

    m_player = std::make_unique<Player>( g_RenderPipeline->GetCamera(), m_scene->GetPhysics() );
    m_player->m_Model = &model;
    m_player->m_Flashlight = m_flashlight;
}
