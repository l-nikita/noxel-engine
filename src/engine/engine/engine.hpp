#pragma once

#include <chrono>

#include "common.hpp"
#include "assetsystem/iassetsystem.hpp"
#include "engine/iapplication.hpp"
#include "engine/iengine.hpp"
#include "input/iinput.hpp"
#include "physics/iphysics.hpp"
#include "renderer/irenderpipeline.hpp"
#include "renderer/rendersystem.hpp"
#include "renderer/resourcemanager.hpp"

//-----------------------------------------------------------------------------

class IGui;
union SDL_Event;

//-----------------------------------------------------------------------------

using fs::IFileSystem;
using assets::IAssetSystem;
using input::IInput;
using phys::IPhysics;
using render::RenderSystem;
using render::ResourceManager;
using render::IRenderPipeline;

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
class Engine final : public IEngine
{
public:
    Engine() = default;

    Engine( const Engine& ) = delete;
    Engine& operator=( const Engine& ) = delete;

    void Initialize( EngineArgs args ) override;

    void Run( std::unique_ptr<IApplication> application ) override;
    void Quit() override;
    void Shutdown() override;

    bool IsRunning() override;

    void Update() override;
    void FixedUpdate() override;
    void Render() override;

    //-------------------------------------------------

    // Current active window
    Window* GetPrimaryWindow() override;

    //-------------------------------------------------

    std::chrono::duration<float> DeltaDuration() const;
    float DeltaTime() override;
    float FixedAlpha() override;

    std::chrono::duration<float> ElapsedDuration() const;
    float ElapsedTime() override;

    float GetFPS() override;

    //-------------------------------------------------

    GraphicsAPI GetGraphicsAPI() override;

private:
    void SetupWindow();

    void HandleEvents();
    void OnEvent( const SDL_Event& event );

private:
    void InitializeSystems();
    void ShutdownSystems();

    IFileSystem* m_fileSystem = nullptr;
    IAssetSystem* m_assetSystem = nullptr;
    IInput* m_input = nullptr;
    IPhysics* m_physics = nullptr;
    RenderSystem* m_render = nullptr;
    ResourceManager* m_resources = nullptr;
    IRenderPipeline* m_renderPipeline = nullptr;
    // IGui* m_gui = nullptr;

    std::vector<ISystem*> m_systems = {};

private:
    EngineArgs m_args;

    std::unique_ptr<IApplication> m_application;

    Window* m_primaryWindow = nullptr;
    std::vector<std::unique_ptr<Window>> m_windows = {};

    bool m_isRunning = false;
    float m_accumulator = 0.0f;

    std::chrono::duration<float> m_deltaTime = {};
    std::chrono::duration<float> m_elapsedTime = {};

    GraphicsAPI m_graphicsAPI = GraphicsAPI::NONE;
};
