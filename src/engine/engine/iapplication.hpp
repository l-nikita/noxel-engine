#pragma once

//-----------------------------------------------------------------------------
// Implemented by the game.
//-----------------------------------------------------------------------------
class IApplication
{
public:
    virtual ~IApplication() = default;

    // All engine systems are alive in both Initialize and Shutdown
    virtual void Initialize() = 0;
    virtual void Shutdown() = 0;

    virtual void HandleInput() = 0;
    virtual void FixedUpdate( float dt ) = 0;
    virtual void Update( float dt ) = 0;
    virtual void Render() = 0;
};
