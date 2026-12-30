#include "server/entities/player.hpp"

#include <algorithm>
#include <bit>
#include <limits>

#include "game/shared/scene.hpp"
#include "physics/iphysicsworld.hpp"
#include "server/entities/door.hpp"
#include "shared/buttons.hpp"
#include "shared/character.hpp"

namespace sandbox
{
    constexpr auto CHARACTER_RADIUS = 0.3f;
    constexpr auto CHARACTER_HEIGHT = 1.7f;
    constexpr auto CHARACTER_MAX_SPEED = 7.0f;
    constexpr auto CHARACTER_GROUND_ACCELERATION = 45.0f;
    constexpr auto CHARACTER_GROUND_DECELERATION = 35.0f;
    constexpr auto CHARACTER_AIR_ACCELERATION = 8.0f;
    constexpr auto CHARACTER_JUMP_SPEED = 8.0f;
    constexpr auto CHARACTER_GRAVITY_SCALE = 2.0f;
    constexpr auto CHARACTER_JUMP_BUFFER_TIME = 0.12f;
    constexpr auto CHARACTER_COYOTE_TIME = 0.1f;
    constexpr auto CHARACTER_USE_DISTANCE = 3.0f;

    //-----------------------------------------------------------------------------
    static glm::vec3 MoveTowards( const glm::vec3& current, const glm::vec3& target, const float maxDelta )
    {
        const auto delta = target - current;
        const auto distance = glm::length( delta );

        if ( distance <= maxDelta || distance <= std::numeric_limits<float>::epsilon() )
            return target;

        return current + delta * ( maxDelta / distance );
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void Player::OnSpawn()
    {
        static_assert( CHARACTER_HEIGHT > 2.0f * CHARACTER_RADIUS );

        SetScale( glm::vec3( CHARACTER_RADIUS, CHARACTER_HEIGHT * 0.5f, CHARACTER_RADIUS ) );
        m_character = GetScene().GetPhysics().CreateCharacter( {.Radius = CHARACTER_RADIUS, .Height = CHARACTER_HEIGHT},
                                                               GetPosition() );
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void Player::SetInput( const game::PlayerInput& input )
    {
        const auto rotation = glm::angleAxis( glm::radians( input.Yaw ), TRANSFORM_UP );
        m_moveInput = rotation * glm::vec3( input.Move.x, 0.0f, input.Move.y );
        SetRotation( rotation );

        const auto pressed = input.Buttons & ~m_buttons;
        m_buttons = input.Buttons;

        if ( pressed & BUTTON_JUMP )
            m_jumpBufferRemaining = CHARACTER_JUMP_BUFFER_TIME;
        if ( pressed & BUTTON_USE )
            Use( input.Yaw, input.Pitch );
    }

    void Player::Use( const float yaw, const float pitch )
    {
        const auto look = glm::angleAxis( glm::radians( yaw ), TRANSFORM_UP )
                          * glm::angleAxis( glm::radians( pitch ), TRANSFORM_RIGHT );
        const auto eyePos = GetPosition() + TRANSFORM_UP * CHARACTER_EYE_HEIGHT;

        const auto hit = GetScene().GetPhysics().Raycast(
            eyePos, eyePos + look * TRANSFORM_FORWARD * CHARACTER_USE_DISTANCE );
        if ( !hit )
            return;

        if ( auto* door = dynamic_cast<Door*>(GetScene().GetEntity( std::bit_cast<game::EntityId>( hit->UserData ) )) )
            door->Use();
    }

    void Player::OnFixedUpdate( const float dt )
    {
        if ( GetPosition() != m_character->GetPosition() )
            m_character->SetPosition( GetPosition() );

        UpdateMovement( dt );
        m_character->Update( dt, GetScene().GetPhysics().GetGravity() * CHARACTER_GRAVITY_SCALE );

        SetPosition( m_character->GetPosition() );
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    void Player::UpdateMovement( const float dt )
    {
        constexpr auto up = TRANSFORM_UP;
        const auto currentVelocity = m_character->GetLinearVelocity();
        const auto currentVerticalVelocity = glm::dot( currentVelocity, up ) * up;
        const auto currentHorizontalVelocity = currentVelocity - currentVerticalVelocity;
        const auto groundVelocity = m_character->GetGroundVelocity();
        const auto groundVerticalVelocity = glm::dot( groundVelocity, up ) * up;
        const auto groundHorizontalVelocity = groundVelocity - groundVerticalVelocity;
        const auto movingTowardsGround = glm::dot( currentVerticalVelocity - groundVerticalVelocity, up ) < 0.1f;
        const auto grounded = m_character->IsOnGround() && movingTowardsGround;

        if ( grounded )
            m_coyoteTimeRemaining = CHARACTER_COYOTE_TIME;
        else
            m_coyoteTimeRemaining = std::max( 0.0f, m_coyoteTimeRemaining - dt );

        m_jumpBufferRemaining = std::max( 0.0f, m_jumpBufferRemaining - dt );

        const auto wishVelocity = m_moveInput * CHARACTER_MAX_SPEED;
        const auto jumpRequested = m_jumpBufferRemaining > 0.0f && m_coyoteTimeRemaining > 0.0f;
        glm::vec3 velocity;

        if ( grounded )
        {
            const auto relativeHorizontalVelocity = currentHorizontalVelocity - groundHorizontalVelocity;
            const auto acceleration = glm::dot( m_moveInput, m_moveInput ) > 0.0f
                                          ? CHARACTER_GROUND_ACCELERATION
                                          : CHARACTER_GROUND_DECELERATION;
            velocity = groundVelocity + MoveTowards( relativeHorizontalVelocity, wishVelocity, acceleration * dt );
        } else
        {
            auto horizontalVelocity = currentHorizontalVelocity;
            if ( glm::dot( m_moveInput, m_moveInput ) > 0.0f )
                horizontalVelocity = MoveTowards( horizontalVelocity, wishVelocity,
                                                  CHARACTER_AIR_ACCELERATION * dt );

            velocity = currentVerticalVelocity + horizontalVelocity;
        }

        if ( jumpRequested )
        {
            if ( !grounded )
                velocity -= std::min( glm::dot( velocity, up ), 0.0f ) * up;

            velocity += CHARACTER_JUMP_SPEED * up;
            m_jumpBufferRemaining = 0.0f;
            m_coyoteTimeRemaining = 0.0f;
        }

        velocity += GetScene().GetPhysics().GetGravity() * CHARACTER_GRAVITY_SCALE * dt;
        m_character->SetLinearVelocity( velocity );
    }
}
