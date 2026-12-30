#include "physics/jolt/jcharacter.hpp"

#include <cassert>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>

#include "physics/jolt/jphysics_layers.hpp"
#include "physics/jolt/jphysics_utils.hpp"

namespace phys
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    JCharacter::JCharacter( JPH::PhysicsSystem& system, JPH::TempAllocator& tempAllocator,
                            const CharacterDesc& desc, const glm::vec3& position )
        : m_system( system ), m_tempAllocator( tempAllocator )
    {
        assert( desc.Height > 2.0f * desc.Radius );

        const JPH::Ref settings = new JPH::CharacterVirtualSettings();
        settings->mShape = JPH::RotatedTranslatedShapeSettings(
            JPH::Vec3( 0.0f, 0.5f * desc.Height, 0.0f ),
            JPH::Quat::sIdentity(),
            new JPH::CapsuleShape( 0.5f * desc.Height - desc.Radius, desc.Radius )
        ).Create().Get();
        settings->mSupportingVolume = JPH::Plane( JPH::Vec3::sAxisY(), -desc.Radius );

        m_character = new JPH::CharacterVirtual( settings, utils::JPH_Vec3_GLM( position ),
                                                 JPH::Quat::sIdentity(), &m_system );
    }

    //-----------------------------------------------------------------------------
    void JCharacter::Update( const float dt, const glm::vec3& gravity )
    {
        m_character->ExtendedUpdate( dt,
                                     utils::JPH_Vec3_GLM( gravity ),
                                     {},
                                     m_system.GetDefaultBroadPhaseLayerFilter( Layers::MOVING ),
                                     m_system.GetDefaultLayerFilter( Layers::MOVING ),
                                     {},
                                     {},
                                     m_tempAllocator );
    }

    //-----------------------------------------------------------------------------
    glm::vec3 JCharacter::GetPosition() const
    {
        return utils::GLM_Vec3_JPH( m_character->GetPosition() );
    }

    void JCharacter::SetPosition( const glm::vec3& position )
    {
        m_character->SetPosition( utils::JPH_Vec3_GLM( position ) );

        // Otherwise it still stands on the old ground until the next update
        m_character->RefreshContacts( m_system.GetDefaultBroadPhaseLayerFilter( Layers::MOVING ),
                                      m_system.GetDefaultLayerFilter( Layers::MOVING ),
                                      {},
                                      {},
                                      m_tempAllocator );
    }

    glm::vec3 JCharacter::GetLinearVelocity() const
    {
        return utils::GLM_Vec3_JPH( m_character->GetLinearVelocity() );
    }

    void JCharacter::SetLinearVelocity( const glm::vec3& velocity )
    {
        m_character->SetLinearVelocity( utils::JPH_Vec3_GLM( velocity ) );
    }

    //-----------------------------------------------------------------------------
    bool JCharacter::IsOnGround() const
    {
        return m_character->GetGroundState() == JPH::CharacterVirtual::EGroundState::OnGround;
    }

    glm::vec3 JCharacter::GetGroundVelocity()
    {
        // The ground could have changed its velocity since the last update
        m_character->UpdateGroundVelocity();
        return utils::GLM_Vec3_JPH( m_character->GetGroundVelocity() );
    }
}
