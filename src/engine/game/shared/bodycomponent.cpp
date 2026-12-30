#include "game/shared/bodycomponent.hpp"

#include <bit>

#include "game/shared/scene.hpp"

namespace game
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    BodyComponent::BodyComponent( const phys::BodyDesc& desc )
        : m_desc( desc )
    {
    }

    //-----------------------------------------------------------------------------
    void BodyComponent::OnSpawn()
    {
        const auto& entity = GetOwner();

        m_desc.UserData = std::bit_cast<std::uint64_t>( entity.GetId() );
        m_body = GetScene().GetPhysics().CreateBody( m_desc, entity.GetPosition(), entity.GetRotation() );
    }

    void BodyComponent::OnDestroy()
    {
        if ( m_body )
            GetScene().GetPhysics().DestroyBody( m_body );
    }

    //-----------------------------------------------------------------------------
    void BodyComponent::MovePhysicsTransform( float dt )
    {
        if ( !m_body || m_desc.Type != phys::BodyType::KINEMATIC )
            return;

        auto& entity = GetOwner();
        entity.GetScene().GetPhysics().MoveKinematic( m_body, entity.GetPosition(), entity.GetRotation(), dt );
    }

    void BodyComponent::UpdatePhysicsTransform()
    {
        if ( !m_body || m_desc.Type != phys::BodyType::DYNAMIC )
            return;

        // shortcut: moves in physics steps, interpolate on the client when it gets its own scene
        const auto& physics = GetScene().GetPhysics();
        auto& entity = GetOwner();

        entity.SetPosition( physics.GetPosition( m_body ) );
        entity.SetRotation( physics.GetRotation( m_body ) );
    }
}
