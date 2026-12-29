#include <cstdlib>
#include <print>

#include "engine/engine.hpp"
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

class ResourcesTest final : public IApplication
{
public:
    void Initialize() override
    {
        if ( TestResources() )
            g_ExitCode = EXIT_SUCCESS;
    }

    void Shutdown() override {}
    void HandleInput() override {}
    void FixedUpdate( float ) override {}
    void Update( float ) override { g_Engine->Quit(); }
};

int main()
{
    g_Engine = new Engine();
    g_Engine->Initialize( EngineArgs{"../src/tests/assets", GAME_DIR} );
    g_Engine->Run( std::make_unique<ResourcesTest>() );

    delete g_Engine;
    g_Engine = nullptr;

    return g_ExitCode;
}
