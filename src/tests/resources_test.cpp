#include <cstdlib>
#include <print>

#include "engine/engine.hpp"
#include "game/client/components/c_lightcomponent.hpp"
#include "game/client/components/c_modelcomponent.hpp"
#include "game/client/render/scenerenderer.hpp"
#include "game/shared/scene.hpp"
#include "game/shared/components/skycomponent.hpp"
#include "renderer/irenderpipeline.hpp"
#include "renderer/lighting.hpp"
#include "renderer/resourcemanager.hpp"

static int g_ExitCode = EXIT_FAILURE;

#define CHECK(expr)                                               \
    if ( !( expr ) )                                              \
    {                                                             \
        std::println( "line {}: failed: {}", __LINE__, #expr );   \
        return false;                                             \
    }

static bool TestResources()
{
    auto good = g_Resources->GetMaterial( "good.nmt" );
    auto twin = g_Resources->GetMaterial( "twin.nmt" );

    // The same material and the same texture are loaded once
    CHECK( good == g_Resources->GetMaterial( "good.nmt" ) );
    CHECK( good != twin );
    CHECK( good->GetTexture( "color" ) );
    CHECK( good->GetTexture( "color" ) == twin->GetTexture( "color" ) );

    // sRGB and linear versions are different textures
    CHECK( good->GetTexture( "color" ) != good->GetTexture( "rough" ) );

    // Missing and broken files give a placeholder
    const auto error = g_Resources->GetMaterial( "missing.nmt" );
    CHECK( error && error->GetTexture( "color" ) );
    CHECK( g_Resources->GetMaterial( "broken.nmt" ) == error );

    const auto brokenTexture = g_Resources->GetMaterial( "broken_texture.nmt" );
    CHECK( brokenTexture != error );
    CHECK( brokenTexture->GetTexture( "color" ) );

    // Used resources survive, unused ones wait for CollectUnused
    const std::weak_ptr weakGood = good;
    const Diligent::RefCntWeakPtr<Diligent::ITexture> weakColor( good->GetTexture( "color" ) );

    good.reset();
    CHECK( !weakGood.expired() );

    g_Resources->FreeUnused();
    CHECK( weakGood.expired() );
    CHECK( weakColor.IsValid() ); // twin still uses it

    twin.reset();
    g_Resources->FreeUnused();
    CHECK( !weakColor.IsValid() );

    // An unloaded resource can be loaded again
    CHECK( g_Resources->GetMaterial( "good.nmt" )->GetTexture( "color" ) );

    return true;
}

static bool TestModels()
{
    const auto error = g_Resources->GetErrorMaterial();
    const auto good = g_Resources->GetMaterial( "good.nmt" );
    const auto twin = g_Resources->GetMaterial( "twin.nmt" );

    // Both formats: a listed slot gets its material, the other one gets "default"
    for ( const auto path: {"two_slots_obj.nmdl", "two_slots_gltf.nmdl"} )
    {
        const auto model = g_Resources->GetModel( path );
        CHECK( model == g_Resources->GetModel( path ) );

        const auto& parts = model->GetParts();
        CHECK( parts.size() == 2 );
        CHECK( parts[ 0 ].Slot == "wall" && parts[ 0 ].DefaultMaterial == twin );
        CHECK( parts[ 1 ].Slot == "glass" && parts[ 1 ].DefaultMaterial == good );
        CHECK( parts[ 0 ].MeshResource.GetIndexCount() == 3 );
        CHECK( parts[ 1 ].MeshResource.GetIndexCount() == 6 );
    }

    // Old files without "materials" still load
    const auto old = g_Resources->GetModel( "no_materials.nmdl" );
    CHECK( old->GetParts().size() == 2 );
    CHECK( old->GetParts()[ 0 ].DefaultMaterial == error );

    // Missing and broken files give a placeholder
    const auto placeholder = g_Resources->GetModel( "missing.nmdl" );
    CHECK( placeholder && placeholder->GetParts().size() == 1 );
    CHECK( placeholder->GetParts()[ 0 ].DefaultMaterial == error );
    CHECK( g_Resources->GetModel( "broken.nmdl" ) == placeholder );

    // A used model keeps its materials, an unused one releases them in the same call
    auto model = g_Resources->GetModel( "own_material.nmdl" );
    const std::weak_ptr weakModel = model;
    const std::weak_ptr weakMaterial = model->GetParts()[ 0 ].DefaultMaterial;

    g_Resources->FreeUnused();
    CHECK( !weakMaterial.expired() );

    model.reset();
    g_Resources->FreeUnused();
    CHECK( weakModel.expired() && weakMaterial.expired() );

    return true;
}

static bool TestSceneRenderer()
{
    const auto model = g_Resources->GetModel( "two_slots_obj.nmdl" );
    const auto good = g_Resources->GetMaterial( "good.nmt" );
    const auto twin = g_Resources->GetMaterial( "twin.nmt" );

    game::Scene scene;
    game::SceneRenderer renderer;

    auto& entity = scene.CreateEntity<game::Entity>();
    auto& component = entity.AddComponent<game::C_ModelComponent>( model );
    entity.SetPosition( {1.0f, 2.0f, 3.0f} );
    CHECK( renderer.BuildRenderablesList( scene ).empty() ); // not spawned yet

    entity.Spawn();
    const auto& items = renderer.BuildRenderablesList( scene );
    CHECK( items.size() == 2 );
    CHECK( items[ 0 ].MeshResource == &model->GetParts()[ 0 ].MeshResource );
    CHECK( items[ 0 ].MaterialResource == twin.get() && items[ 1 ].MaterialResource == good.get() );
    CHECK( items[ 1 ].Transform[ 3 ] == glm::vec4( 1.0f, 2.0f, 3.0f, 1.0f ) );

    // An override changes one slot of one entity, the shared model stays the same
    component.SetMaterial( "wall", good );
    CHECK( renderer.BuildRenderablesList( scene )[ 0 ].MaterialResource == good.get() );
    CHECK( model->GetParts()[ 0 ].DefaultMaterial == twin );

    component.SetMaterial( twin );
    renderer.BuildRenderablesList( scene );
    CHECK( items[ 0 ].MaterialResource == twin.get() && items[ 1 ].MaterialResource == twin.get() );

    component.SetEnabled( false );
    CHECK( renderer.BuildRenderablesList( scene ).empty() );

    component.SetEnabled( true );
    entity.Destroy();
    scene.Update( 0.1f );
    CHECK( renderer.BuildRenderablesList( scene ).empty() );

    return true;
}

// The server only changes the fields, see what it does to the renderer
static bool TestNetworkedModel()
{
    const auto model = g_Resources->GetModel( "two_slots_obj.nmdl" );
    const auto good = g_Resources->GetMaterial( "good.nmt" );
    const auto twin = g_Resources->GetMaterial( "twin.nmt" );

    game::Scene scene;
    game::SceneRenderer renderer;

    auto& entity = scene.CreateEntity<game::Entity>();
    auto& component = entity.AddComponent<game::C_ModelComponent>();
    entity.Spawn();
    CHECK( renderer.BuildRenderablesList( scene ).empty() ); // no model yet

    component.m_Model = "two_slots_obj.nmdl";
    component.OnDataChanged();
    const auto& items = renderer.BuildRenderablesList( scene );
    CHECK( items.size() == 2 && items[ 0 ].MeshResource == &model->GetParts()[ 0 ].MeshResource );
    CHECK( items[ 0 ].MaterialResource == twin.get() && items[ 1 ].MaterialResource == good.get() );

    component.m_Material = "good.nmt";
    component.OnDataChanged();
    renderer.BuildRenderablesList( scene );
    CHECK( items[ 0 ].MaterialResource == good.get() && items[ 1 ].MaterialResource == good.get() );

    // Back to the materials of the model
    component.m_Material.clear();
    component.OnDataChanged();
    renderer.BuildRenderablesList( scene );
    CHECK( items[ 0 ].MaterialResource == twin.get() );

    component.m_Visible = false;
    CHECK( renderer.BuildRenderablesList( scene ).empty() );

    return true;
}

static bool TestNetworkedLight()
{
    const auto& lights = g_RenderPipeline->GetLightManager()->GetLights();
    const auto count = lights.size();

    {
        game::Scene scene;
        auto& entity = scene.CreateEntity<game::Entity>();
        auto& component = entity.AddComponent<game::C_LightComponent>();
        entity.SetPosition( {1.0f, 2.0f, 3.0f} );
        entity.Spawn();

        component.m_Color = {1.0f, 0.0f, 0.0f};
        component.UpdateLight();
        CHECK( lights.size() == count + 1 );
        CHECK( lights.back().Light->IsEnabled() && lights.back().Light->GetColor() == component.m_Color );
        CHECK( lights.back().Light->GetPosition() == entity.GetPosition() );

        component.m_On = false;
        component.UpdateLight();
        CHECK( !lights.back().Light->IsEnabled() );

        // Recreated, not duplicated
        component.m_Type = render::lighting::LIGHT_SPOT;
        component.m_Shadows = true;
        component.UpdateLight();
        CHECK( lights.size() == count + 1 );
        CHECK( lights.back().Light->IsA( render::lighting::LIGHT_SPOT ) && lights.back().ShadowMap->GetSRV() );

        entity.Destroy();
        scene.Update( 0.1f );
        CHECK( lights.size() == count );

        auto& other = scene.CreateEntity<game::Entity>();
        other.AddComponent<game::C_LightComponent>().UpdateLight();
        CHECK( lights.size() == count + 1 );
    }

    // Goes away together with the scene
    CHECK( lights.size() == count );
    return true;
}

static bool TestSky()
{
    game::Scene scene;
    game::SceneRenderer renderer;

    auto& entity = scene.CreateEntity<game::Entity>();
    auto& sky = entity.AddComponent<game::SkyComponent>( "materials/skybox.nmt" );
    CHECK( renderer.GetSky( scene ).empty() ); // not spawned yet

    entity.Spawn();
    CHECK( renderer.GetSky( scene ) == "materials/skybox.nmt" );
    renderer.Render( scene );

    // Missing one is reported and gives a black sky
    sky.m_Material = "missing.nmt";
    renderer.Render( scene );

    sky.SetEnabled( false );
    CHECK( renderer.GetSky( scene ).empty() );
    renderer.Render( scene );

    sky.SetEnabled( true );
    entity.Destroy();
    scene.Update( 0.1f );
    CHECK( renderer.GetSky( scene ).empty() );

    return true;
}

class ResourcesTest final : public IApplication
{
public:
    void Initialize() override
    {
        if ( TestResources() && TestModels() && TestSceneRenderer()
             && TestNetworkedModel() && TestNetworkedLight() && TestSky() )
            g_ExitCode = EXIT_SUCCESS;
    }

    void Shutdown() override
    {
    }

    void HandleInput() override
    {
    }

    void FixedUpdate( float ) override
    {
    }

    void Update( float ) override { g_Engine->Quit(); }

    void Render() override
    {
    }
};

int main()
{
    g_Engine = new Engine();
    g_Engine->Initialize( EngineArgs{"../src/tests/assets", "Resources Test", GAME_DIR} );
    g_Engine->Run( std::make_unique<ResourcesTest>() );

    delete g_Engine;
    g_Engine = nullptr;

    return g_ExitCode;
}
