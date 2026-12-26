#include <algorithm>
#include <chrono>
#include <string>
#include <SDL3/SDL.h>

#include "engine.hpp"
#include "window.hpp"
#include "assetsystem/assetsystem.hpp"
#include "dbg/debug.hpp"
#include "dbg/cmd/cmd.hpp"
#include "physics/physics.hpp"
#include "renderer/irenderpipeline.hpp"

#include "player.hpp"

IEngine* g_Engine = nullptr;
Player* g_Player = nullptr;

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
void Engine::Initialize()
{
    CMD_INFO( "Hello! I am engine!", cmd::ENGINE );

#ifdef _DEBUG
    CMD_INFO( "Built in DEBUG mode", cmd::ENGINE );
#else
    CMD_INFO( "Built in RELEASE mode", cmd::ENGINE );
#endif

    if ( !SDL_Init( SDL_INIT_VIDEO | SDL_INIT_EVENTS ) )
        FATAL_ERROR( "SDL_Init Error: " + std::string(SDL_GetError()), cmd::ENGINE );

    SetupWindow();

#ifdef PLATFORM_WIN32
    m_graphicsAPI = GraphicsAPI::DIRECTX11;
#else
    m_graphicsAPI = GraphicsAPI::VULKAN;
#endif

    InitializeSystems();

    cmd::CMD::Get().Setup();

    cmd::RegisterCommand( "quit", "", [this]
    {
        Quit();
    } );

    if ( g_RenderPipeline )
        g_Player = new Player( g_RenderPipeline->GetCamera() );

    CMD_INFO( "Engine initialized successfully", cmd::ENGINE );
}

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
void Engine::Shutdown()
{
    Quit();

    if ( g_Player )
        delete g_Player, g_Player = nullptr;

    ShutdownSystems();

    m_primaryWindow = nullptr;
    m_windows.clear();

    SDL_Quit();
    CMD_INFO( "Engine stopped", cmd::ENGINE );
}

bool Engine::IsRunning()
{
    return m_isRunning;
}

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
Window* Engine::GetPrimaryWindow()
{
    return m_primaryWindow;
}

std::chrono::duration<float> Engine::DeltaDuration() const
{
    return m_deltaTime;
}

float Engine::DeltaTime()
{
    return m_deltaTime.count();
}

float Engine::FixedAlpha()
{
    constexpr float cFixedDeltaTime = 1.0f / 60.0f;
    return std::clamp( m_accumulator / cFixedDeltaTime, 0.0f, 1.0f );
}

std::chrono::duration<float> Engine::ElapsedDuration() const
{
    return m_elapsedTime;
}

float Engine::ElapsedTime()
{
    return m_elapsedTime.count();
}

float Engine::GetFPS()
{
    return 1.0f / DeltaTime();
}

GraphicsAPI Engine::GetGraphicsAPI()
{
    return m_graphicsAPI;
}

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
void Engine::SetupWindow()
{
    m_windows.push_back( std::make_unique<Window>( ENGINE_NAME, 1280, 720 ) );
    m_primaryWindow = m_windows.back().get();
}
