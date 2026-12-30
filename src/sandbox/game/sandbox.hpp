#pragma once

#include <memory>

#include <glm/gtc/quaternion.hpp>
#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyID.h>

#include "engine/iapplication.hpp"
#include "game/client/scenerenderer.hpp"
#include "game/shared/scene.hpp"
#include "player.hpp"
#include "renderer/material.hpp"
#include "renderer/model.hpp"

//-----------------------------------------------------------------------------
// Demo scene used to check the engine
//-----------------------------------------------------------------------------
class Sandbox final : public IApplication
{
public:
    void Initialize() override;
    void Shutdown() override;

    void HandleInput() override;
    void FixedUpdate( float dt ) override;
    void Update( float dt ) override;
    void Render() override;

private:
    void SetupBodies();
    void SetupModels();
    void SetupLights();
    void SetupPlayer();

private:
    std::unique_ptr<game::Scene> m_scene;
    game::SceneRenderer m_sceneRenderer;

    std::unique_ptr<Player> m_player;

    std::shared_ptr<render::Model> m_cube;
    std::shared_ptr<render::Material> m_metal;

    game::EntityId m_orbit;

    render::lighting::Light* m_light1 = nullptr;
    render::lighting::Light* m_light2 = nullptr;
    render::lighting::Light* m_light4 = nullptr;
    render::lighting::Light* m_flashlight = nullptr;

    glm::quat m_flashlightRot = glm::quat();

    JPH::BodyID m_orbitBody;
};
