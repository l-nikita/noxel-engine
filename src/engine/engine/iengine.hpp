#pragma once

#include <filesystem>
#include <memory>
#include <string>

#include "common.hpp"

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
enum class GraphicsAPI : int
{
    NONE,
    DIRECTX11,
    VULKAN,
};

//-----------------------------------------------------------------------------

class IApplication;
class Window;

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
struct EngineArgs
{
    std::string AppName;
    std::string AppTitle;
    std::filesystem::path RootDir = {};
};

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
class IEngine
{
public:
    virtual ~IEngine() = default;

    virtual void Initialize( EngineArgs args ) = 0;

    virtual void Run( std::unique_ptr<IApplication> application ) = 0;
    virtual void Quit() = 0;
    virtual void Shutdown() = 0;
    virtual bool IsRunning() = 0;

    virtual void Update() = 0;
    virtual void FixedUpdate() = 0;
    virtual void Render() = 0;

    virtual float DeltaTime() = 0;
    virtual float FixedAlpha() = 0;
    virtual float ElapsedTime() = 0;
    virtual float GetFPS() = 0;

    virtual Window* GetPrimaryWindow() = 0;

    virtual GraphicsAPI GetGraphicsAPI() = 0;
};

extern IEngine* g_Engine;
