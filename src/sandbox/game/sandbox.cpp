#include "sandbox.hpp"

#include <glm/gtx/quaternion.hpp>

#include "assetsystem/iassetsystem.hpp"
#include "assetsystem/materialdata.hpp"
#include "assetsystem/modeldata.hpp"
#include "assetsystem/utils/meshbuilder.hpp"
#include "dbg/debug.hpp"
#include "engine/iengine.hpp"
#include "physics/physics.hpp"
#include "renderer/camera.hpp"
#include "renderer/irenderpipeline.hpp"
#include "renderer/lighting.hpp"
#include "renderer/modelrenderer.hpp"
#include "renderer/rendersystem.hpp"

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
    SetupBodies();
    SetupModels();
    SetupLights();
    SetupPlayer();
}

void Sandbox::Shutdown()
{
    m_player.reset();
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
    phys::GetPhysics()->GetSystem()->GetBodyInterface().SetPositionAndRotation(
        m_orbitBody,
        utils::JPH_Vec3_GLM( GetOrbitPosition( time ) ),
        utils::JPH_Quat_GLM( GetOrbitRotation( time ) ),
        JPH::EActivation::Activate );
}

void Sandbox::Update( const float dt )
{
    m_player->Update();
    m_player->Draw();

    const auto time = g_Engine->ElapsedTime();

    m_orbitModel->SetPosition( GetOrbitPosition( time ) );
    m_orbitModel->SetRotation( GetOrbitRotation( time ) );

    m_light1->SetPosition( glm::vec3( sin( time ) * 5.0f, -3.0f, cos( time ) * 5.0f ) );
    m_light2->LookAt( m_orbitModel->GetPosition() );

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
void Sandbox::SetupBodies()
{
    const auto createBox = []( const JPH::RVec3& pos, const JPH::Vec3& halfExtent, const JPH::ObjectLayer layer )
    {
        return phys::JoltPhysics::CreateShapeBox(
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

    phys::GetPhysics()->GetSystem()->OptimizeBroadPhase();
}

//-----------------------------------------------------------------------------
void Sandbox::SetupModels()
{
    const auto loadMaterial = []( const char* path )
    {
        const auto id = g_Assets->FindAsset( path, assets::Type::MATERIAL );
        if ( !id )
            FATAL_ERROR( std::string( "Sandbox material not found: " ) + path, cmd::ENGINE );

        return std::make_unique<Material>( *g_Assets->LoadData<assets::MaterialData>( *id ) );
    };

    const auto loadMesh = []( const char* path )
    {
        const auto id = g_Assets->FindAsset( path, assets::Type::MODEL );
        if ( !id )
            FATAL_ERROR( std::string( "Sandbox model not found: " ) + path, cmd::ENGINE );

        return std::make_unique<Mesh>( g_Render->GetDevice(),
                                       g_Assets->LoadData<assets::ModelData>( *id )->Meshes.front() );
    };

    m_metal = loadMaterial( "materials/metal/diamond_plate_007d/diamond_plate_007d.nmt" );
    m_ground = loadMaterial( "materials/ground/ground_048/ground_048.nmt" );
    m_tile = loadMaterial( "materials/tile/tiles_012/tiles_012.nmt" );
    m_marble = loadMaterial( "materials/tile/marble_012/marble_012.nmt" );

    m_monkey = loadMesh( "models/monkey_smooth.nmdl" );
    m_teapot = loadMesh( "models/utah_teapot.nmdl" );
    m_cube = std::make_unique<Mesh>( g_Render->GetDevice(), MeshBuilder::Get().CreateCube() );
    m_floorCube = std::make_unique<Mesh>( g_Render->GetDevice(), MeshBuilder::Get().CreateCube( 8.0f ) );

    //-----------------------------------------------------------------------------
    const auto addModel = []( const std::unique_ptr<Mesh>& mesh, const std::unique_ptr<Material>& material,
                              const glm::vec3& pos, const glm::vec3& scale = glm::vec3( 1.0f ) )
    {
        auto model = std::make_unique<ModelRenderer>( mesh.get(), material.get() );
        model->SetPosition( pos );
        model->SetScale( scale );

        auto* result = model.get();
        g_RenderPipeline->AddModel( std::move( model ) );
        return result;
    };

    addModel( m_teapot, m_marble, {-10.0f, -2.0f, 5.0f}, glm::vec3( 0.5f ) );
    addModel( m_cube, m_metal, {0.0f, -3.0f, -5.0f} );
    addModel( m_cube, m_ground, {0.0f, -3.0f, 15.0f} );
    addModel( m_cube, m_metal, {-5.0f, -3.0f, -2.0f} );
    addModel( m_floorCube, m_tile, {0.0f, -5.0f, 0.0f}, {20.0f, 1.0f, 20.0f} );
    addModel( m_cube, m_metal, {5.0f, -3.0f, 10.0f}, {3.0f, 1.0f, 3.0f} );

    m_orbitModel = addModel( m_monkey, m_metal, {}, glm::vec3( 0.5f ) );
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
    auto model = std::make_unique<ModelRenderer>( m_cube.get(), m_metal.get() );
    model->SetScale( glm::vec3( 0.3f, 1.0f, 0.3f ) );

    m_player = std::make_unique<Player>( g_RenderPipeline->GetCamera() );
    m_player->m_Model = model.get();
    m_player->m_Flashlight = m_flashlight;

    g_RenderPipeline->AddModel( std::move( model ) );
}
