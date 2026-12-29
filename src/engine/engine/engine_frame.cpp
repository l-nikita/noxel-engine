#include "dbg/debug.hpp"
#include "engine/engine.hpp"
#include "engine/window.hpp"
#include "gui/gui.hpp"
#include "gui/igui.hpp"
#include "gui/imgui/debug_menu/debug_menu.hpp"
#include "input/iinput.hpp"
#include "physics/iphysics.hpp"
#include "renderer/irenderpipeline.hpp"
#include "renderer/rendersystem.hpp"

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
void Engine::Run( std::unique_ptr<IApplication> application )
{
    using namespace std::chrono;

    m_application = std::move( application );
    m_application->Initialize();

    auto lastTime = high_resolution_clock::now();
    const auto startTime = high_resolution_clock::now();

    m_isRunning = true;

    while ( m_isRunning )
    {
        auto currentTime = high_resolution_clock::now();
        m_deltaTime = duration<float>( currentTime - lastTime );
        lastTime = currentTime;
        m_elapsedTime = duration<float>( currentTime - startTime );

        HandleEvents();

        m_application->HandleInput();

        PROF_START( "Engine::FixedUpdate", "Engine" );
        FixedUpdate();
        PROF_END( "Engine::FixedUpdate" );

        PROF_START( "Engine::Update", "Engine" );
        Update();
        PROF_END( "Engine::Update" );

        PROF_START( "Engine::Render", "Engine" );
        Render();
        PROF_END( "Engine::Render" );
    }

    m_application->Shutdown();
    m_application.reset();

    Shutdown();
}

void Engine::Quit()
{
    m_isRunning = false;
}

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
void Engine::Update()
{
    m_application->Update( DeltaTime() );

    const bool isGrave = g_Input->IsKeyPressed( SDL_SCANCODE_GRAVE );
    const bool isF3 = g_Input->IsKeyPressed( SDL_SCANCODE_F3 );
    const bool isF11 = g_Input->IsKeyPressed( SDL_SCANCODE_F11 );

    //const auto gui = dynamic_cast<::Gui*>(m_gui);
    //if ( isGrave )
    //    gui->m_DebugMenu->m_IsVisible = !gui->m_DebugMenu->m_IsVisible;
    if ( isF3 )
        g_Input->SetRelativeMouseMode( !g_Input->GetRelativeMouseMode() );
    else if ( isF11 )
        GetPrimaryWindow()->ToggleFullscreen();

    g_Input->Reset();
}

void Engine::FixedUpdate()
{
    constexpr float cDeltaTime = 1.0f / 60.0f;
    constexpr int cMaxSteps = 5;

    m_accumulator += std::min( DeltaTime(), 0.25f );
    m_accumulator = std::min( m_accumulator, cDeltaTime * cMaxSteps );

    int steps = 0;
    while ( m_accumulator >= cDeltaTime && steps < cMaxSteps )
    {
        m_application->FixedUpdate( cDeltaTime );
        g_Physics->Update( cDeltaTime );

        m_accumulator -= cDeltaTime;
        ++steps;
    }
}

void Engine::Render()
{
    if ( m_render && m_render->GetWindow()->IsMinimized() )
    {
        SDL_Delay( 10 );
        return;
    }

    if ( m_renderPipeline )
        m_renderPipeline->Render();
}
