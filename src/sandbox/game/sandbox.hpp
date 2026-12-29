#pragma once

#include <memory>

#include <glm/gtc/quaternion.hpp>
#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyID.h>

#include "engine/iapplication.hpp"
#include "player.hpp"
#include "renderer/material.hpp"
#include "renderer/mesh.hpp"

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

private:
    void SetupBodies();
    void SetupModels();
    void SetupLights();
    void SetupPlayer();

private:
    std::unique_ptr<Player> m_player;

    std::unique_ptr<render::Mesh> m_cube;
    std::unique_ptr<render::Mesh> m_floorCube;
    std::unique_ptr<render::Mesh> m_monkey;
    std::unique_ptr<render::Mesh> m_teapot;

    std::shared_ptr<render::Material> m_metal;
    std::shared_ptr<render::Material> m_ground;
    std::shared_ptr<render::Material> m_tile;
    std::shared_ptr<render::Material> m_marble;

    // Owned by the render pipeline
    render::ModelRenderer* m_orbitModel = nullptr;

    render::lighting::Light* m_light1 = nullptr;
    render::lighting::Light* m_light2 = nullptr;
    render::lighting::Light* m_light4 = nullptr;
    render::lighting::Light* m_flashlight = nullptr;

    glm::quat m_flashlightRot = glm::quat();

    JPH::BodyID m_orbitBody;
};
