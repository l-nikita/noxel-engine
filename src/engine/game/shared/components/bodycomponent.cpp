#include <bit>

#include "game/shared/components/bodycomponent.hpp"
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
        m_bodyPosition = entity.GetPosition();
        m_bodyRotation = entity.GetRotation();
        m_body = GetScene().GetPhysics().CreateBody( m_desc, m_bodyPosition, m_bodyRotation );
    }

    void BodyComponent::OnDestroy()
    {
        if ( m_body )
            GetScene().GetPhysics().DestroyBody( m_body );
    }

    //-----------------------------------------------------------------------------
    void BodyComponent::MovePhysicsTransform( float dt )
    {
        if ( !m_body )
            return;

        auto& physics = GetScene().GetPhysics();
        const auto& entity = GetOwner();
        const auto position = entity.GetPosition();
        const auto rotation = entity.GetRotation();

        // Called even if nothing has moved, otherwise the body keeps its velocity
        if ( m_desc.Type == phys::BodyType::KINEMATIC )
            physics.MoveKinematic( m_body, position, rotation, dt );
        else if ( position != m_bodyPosition || rotation != m_bodyRotation )
            physics.SetTransform( m_body, position, rotation );

        m_bodyPosition = position;
        m_bodyRotation = rotation;
    }

    void BodyComponent::UpdatePhysicsTransform()
    {
        if ( !m_body || m_desc.Type != phys::BodyType::DYNAMIC )
            return;

        const auto& physics = GetScene().GetPhysics();
        auto& entity = GetOwner();

        m_bodyPosition = physics.GetPosition( m_body );
        m_bodyRotation = physics.GetRotation( m_body );
        entity.SetPosition( m_bodyPosition );
        entity.SetRotation( m_bodyRotation );
    }
}
